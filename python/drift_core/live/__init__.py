"""The live session, moved from ds as it was (DS-1071, Owner's decision 2026-12-11): a workspace followed version by
version, served to a browser over HTTP, and to an agent over MCP, by one contract.

The session knows no tool: the tool sets engine.tool once, before a session starts (engine.py says what it is asked).
"""
