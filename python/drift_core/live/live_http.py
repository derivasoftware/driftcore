"""The live session served over HTTP: the routes of the contract, the events a page follows, and the
server that runs them on this machine only."""

from __future__ import annotations

import json
import os
import queue
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

from drift_core.live import engine
from drift_core.live.browser import open_in_browser as browser_open
from drift_core.live.live_contract import LIVE, PORT
from drift_core.live.live_page import shell
from drift_core.live.live_session import Live

# What each GET answers as JSON, and what each POST does with the body it sends: read from the contract.
GETS = LIVE.gets()
POSTS = LIVE.posts()


class Handler(BaseHTTPRequestHandler):
    """One request to a session: handler_for gives each session its own subclass, bound to it."""

    live: Live

    def log_message(self, *a):  # quiet
        pass

    def local(self) -> bool:
        """Whether a request comes from this machine's own page or tools (DS-302).

        The session listens on 127.0.0.1, but any page the browser has open can still send to it:
        a POST from another origin is carried out even though the browser hides the answer, and a
        name that resolves to 127.0.0.1 (DNS rebinding) can read it. So the Host must be this
        session's own name, and an Origin, when the browser sends one, must be this session's.
        """
        port = self.server.server_address[1]
        own = {f"localhost:{port}", f"127.0.0.1:{port}", f"[::1]:{port}"}
        if (self.headers.get("Host") or "") not in own:
            return False
        origin = self.headers.get("Origin")
        return origin is None or origin in {f"http://{h}" for h in own}

    def send(self, code: int, body: bytes, ctype: str) -> None:
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def json(self, obj, code: int = 200) -> None:
        self.send(code, json.dumps(obj).encode(), "application/json")

    def do_GET(self):
        if not self.local():
            self.send(403, b"not this session's page", "text/plain")
            return
        path = self.path.split("?")[0]
        own = {"/": self.front, "/page": self.page, "/drawing": self.drawing, "/events": self.events, "/delta/index": self.index,
               "/source": self.source, "/source/files": self.source, "/place": self.source}
        if path in GETS:
            self.json(GETS[path](self.live))
        elif path in own:
            own[path]()
        elif path.startswith("/delta/step/"):
            self.step(path[len("/delta/step/"):])
        else:
            self.send(404, b"not found", "text/plain")

    def front(self) -> None:
        self.send(200, shell(self.live.title, self.live.workspace).encode(), "text/html; charset=utf-8")

    def index(self) -> None:
        self.send(200, self.live.line.answer_index().encode(), "application/json")

    def step(self, k: str) -> None:
        step = self.live.line.answer_step(k)
        if step is None:
            self.send(404, b"no such step", "text/plain")
        else:
            self.send(200, step.encode(), "application/json")

    def drawing(self) -> None:
        """One diagram of the workspace drawn as the tool draws it, in svg. A name the tool draws nothing for ("") is not
        found; the tool failing is a server error that says why."""
        name = parse_qs(urlparse(self.path).query).get("name", [""])[0]
        try:
            svg = engine.tool.render(self.live.workspace, name, "svg") if name else ""
        except Exception as exc:  # the tool's own failure, answered as such: never read as "no such diagram"
            self.send(500, f"the tool could not draw {name}: {exc}".encode(), "text/plain")
            return
        if not svg:
            self.send(404, b"no such diagram", "text/plain")
            return
        self.send(200, svg.encode(), "image/svg+xml; charset=utf-8")

    def source(self) -> None:
        """Read only: the workspace's files, one of them with the entities written in it, or where an entity is. A file
        the tool does not read is not one of the workspace's."""
        path = urlparse(self.path).path
        q = {k: v[0] for k, v in parse_qs(urlparse(self.path).query).items()}
        files = {os.path.realpath(f): f for f in engine.tool.files(self.live.workspace)}
        rel = lambda f: os.path.relpath(f, self.live.workspace)
        with self.live.lock:
            loaded = self.live.loaded
        if path == "/source/files":
            self.json({"files": sorted(rel(f) for f in files)})
            return
        if loaded is None:
            self.json({"error": "not loaded yet"}, 503)
            return
        if path == "/place":
            e = loaded.find(q.get("id", ""))
            loc = getattr(e, "location", None) if e else None
            if not loc:
                self.json({"error": "no place"}, 404)
                return
            self.json({"file": rel(os.path.realpath(loc.file)), "line": loc.line, "end": loc.end_line})
            return
        want = os.path.realpath(os.path.join(self.live.workspace, q.get("file", "")))
        if want not in files:
            self.json({"error": "not a file of the workspace"}, 404)
            return
        with open(want, encoding="utf-8") as fh:
            text = fh.read()
        model = loaded.model()
        own = model.in_file(files[want]) or model.in_file(os.path.relpath(want))
        ents = [[e.id, e.kind, e.name, e.location.line, e.location.end_line] for e in own if e.location]
        self.json({"file": rel(want), "text": text, "entities": ents})

    def page(self) -> None:
        with self.live.lock:
            page = self.live.page
        self.send(200, page.encode(), "text/html; charset=utf-8")

    def events(self) -> None:
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        live = self.live
        q = live.events.listen()
        q.put(("model", live.state()))
        try:
            while not getattr(live, "stopped", False):
                self.stream(q)
        except (BrokenPipeError, ConnectionResetError, OSError):
            pass
        finally:
            live.events.leave(q)

    def stream(self, q: queue.Queue) -> None:
        """The next event a page follows, or a keep-alive when none came for 15 seconds."""
        try:
            event, data = q.get(timeout=15)
            self.wfile.write(f"event: {event}\ndata: {json.dumps(data)}\n\n".encode())
        except queue.Empty:
            self.wfile.write(b": keep-alive\n\n")
        self.wfile.flush()

    def do_POST(self):
        body = self.rfile.read(int(self.headers.get("Content-Length", 0) or 0))
        if not self.local():
            self.json({"error": "not this session's page"}, 403)
            return
        try:
            data = json.loads(body or b"{}")
        except ValueError:
            data = {}
        if self.path in POSTS:
            self.json(POSTS[self.path](self.live, data))
        else:
            self.json({}, 404)


def handler_for(live: Live) -> type[Handler]:
    """The HTTP handler class serving one session."""
    return type("Handler", (Handler,), {"live": live})


def serve(workspace: str, port: int = PORT, open_browser: bool = False, block: bool = True) -> Live:
    """A session on the workspace, served on the port (0: any free one); the session knows its url and how to stop."""
    live = Live(workspace)
    live.reload()
    server = ThreadingHTTPServer(("127.0.0.1", port), handler_for(live))
    server.daemon_threads = True
    live.port = server.server_address[1]
    live.url = f"http://localhost:{live.port}/"

    def stop() -> None:
        live.stopped = True
        server.shutdown()
        server.server_close()

    live.stop = stop
    threading.Thread(target=live.watch, daemon=True).start()
    print(f"{engine.session()['name']}: {live.workspace} at {live.url}", file=sys.stderr, flush=True)
    if open_browser:
        browser_open(live.url)
    if block:
        server.serve_forever()
    else:
        threading.Thread(target=server.serve_forever, daemon=True).start()
    return live
