# Text files compiled into driftcore (DS-1071, moved from ds's CMakeLists): each file becomes raw string pieces short
# enough for every compiler (MSVC caps one literal), cut at a line end, joined back once at first use.
function(driftcore_embedded_pieces text out)
  set(rest "${text}")
  set(pieces "")
  while(NOT rest STREQUAL "")
    string(LENGTH "${rest}" length)
    if(length LESS_EQUAL 8000)
      set(cut ${length})
    else()
      string(SUBSTRING "${rest}" 0 8000 piece)
      string(FIND "${piece}" "\n" newline REVERSE)
      if(newline LESS 0)
        set(cut 8000)
      else()
        math(EXPR cut "${newline} + 1")
      endif()
    endif()
    string(SUBSTRING "${rest}" 0 ${cut} piece)
    string(SUBSTRING "${rest}" ${cut} -1 rest)
    string(APPEND pieces "R\"DSX(${piece})DSX\",\n")
  endwhile()
  set(${out}
      "${pieces}"
      PARENT_SCOPE)
endfunction()

# driftcore_embed_viewer(out_source): writes the source of drift::core::viewer::Assets from viewer/ and names it in
# out_source; a change to any of the files reconfigures.
function(driftcore_embed_viewer out_source)
  set(dir ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
  file(READ ${dir}/scene.html page)
  file(READ ${dir}/walkplayer.js player)
  file(READ ${dir}/walk.js glue)
  file(READ ${dir}/drawings.js drawings)
  file(READ ${dir}/globalmap.js globalmap)
  file(READ ${dir}/film.js film)
  file(READ ${dir}/delta.js delta)
  file(READ ${dir}/deltatab.js deltatab)
  file(READ ${dir}/core.style coreStyle)
  driftcore_embedded_pieces("${page}" page_pieces)
  driftcore_embedded_pieces("${player}${glue}" walk_pieces)
  driftcore_embedded_pieces("${drawings}" drawings_pieces)
  driftcore_embedded_pieces("${globalmap}" globalmap_pieces)
  driftcore_embedded_pieces("${film}" film_pieces)
  driftcore_embedded_pieces("${delta}" delta_pieces)
  driftcore_embedded_pieces("${deltatab}" deltatab_pieces)
  driftcore_embedded_pieces("${coreStyle}" coreStyle_pieces)
  set(body "#include <string>\n\n#include \"drift/core/format/Format.hpp\"\n#include \"drift/core/viewer/Assets.hpp\"\n\nnamespace drift {\nnamespace core {\nnamespace viewer {\n")
  foreach(asset page walk drawings globalmap film delta deltatab coreStyle)
    string(APPEND body
           "const std::string& Assets::${asset}() {\n  static const char* const pieces[] = {\n${${asset}_pieces}  };\n  static const std::string whole = [] {\n    std::string out;\n    for (const char* piece : pieces) out += piece;\n    return out;\n  }();\n  return whole;\n}\n")
  endforeach()
  # the placer is compiled in packed as a page carries it (DS-1351): viewer/placer.pack, placer.wasm's bytes deflated
  # and written in base64, which tools/placer_wasm.sh writes beside it; a page copies it, and placer() unpacks it
  file(READ ${dir}/placer.pack placer)
  string(STRIP "${placer}" placer)
  driftcore_embedded_pieces("${placer}" placer_pieces)
  string(APPEND body
         "const std::string& Assets::placerPack() {\n  static const char* const pieces[] = {\n${placer_pieces}  };\n  static const std::string whole = [] {\n    std::string out;\n    for (const char* piece : pieces) out += piece;\n    return out;\n  }();\n  return whole;\n}\n")
  string(APPEND body
         "const std::string& Assets::placer() {\n  static const std::string whole = drift::core::format::common::Packing::unpack(placerPack());\n  return whole;\n}\n")
  # the viewer's code and its own styles, compiled in packed as a page carries them (DS-1357): viewer/viewer.pack and
  # viewer/style.pack, which the viewer's page test writes anew with DRIFTCORE_WRITE_FIXTURES=1 and holds to viewer/
  foreach(pack viewer style)
    set(packed "")
    if(EXISTS ${dir}/${pack}.pack)
      file(READ ${dir}/${pack}.pack packed)
      string(STRIP "${packed}" packed)
    endif()
    driftcore_embedded_pieces("${packed}" packed_pieces)
    string(APPEND body
           "const std::string& Assets::${pack}Pack() {\n  static const char* const pieces[] = {\n${packed_pieces}  \"\"};\n  static const std::string whole = [] {\n    std::string out;\n    for (const char* piece : pieces) out += piece;\n    return out;\n  }();\n  return whole;\n}\n")
  endforeach()
  string(APPEND body "}  // namespace viewer\n}  // namespace core\n}  // namespace drift\n")
  set(source ${CMAKE_CURRENT_BINARY_DIR}/generated/drift/core/viewer/Assets.cpp)
  file(WRITE ${source}.in "${body}")
  configure_file(${source}.in ${source} COPYONLY)
  set_property(
    DIRECTORY
    APPEND
    PROPERTY CMAKE_CONFIGURE_DEPENDS ${dir}/scene.html ${dir}/walkplayer.js ${dir}/walk.js ${dir}/drawings.js
             ${dir}/globalmap.js ${dir}/film.js ${dir}/delta.js ${dir}/deltatab.js ${dir}/core.style ${dir}/placer.pack
             ${dir}/viewer.pack ${dir}/style.pack)
  set(${out_source}
      ${source}
      PARENT_SCOPE)
endfunction()
