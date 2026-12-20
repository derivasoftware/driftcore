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
  driftcore_embedded_pieces("${page}" page_pieces)
  driftcore_embedded_pieces("${player}${glue}" walk_pieces)
  driftcore_embedded_pieces("${drawings}" drawings_pieces)
  driftcore_embedded_pieces("${globalmap}" globalmap_pieces)
  driftcore_embedded_pieces("${film}" film_pieces)
  driftcore_embedded_pieces("${delta}" delta_pieces)
  driftcore_embedded_pieces("${deltatab}" deltatab_pieces)
  set(body "#include <string>\n\n#include \"drift/core/viewer/Assets.hpp\"\n\nnamespace drift {\nnamespace core {\nnamespace viewer {\n")
  foreach(asset page walk drawings globalmap film delta deltatab)
    string(APPEND body
           "const std::string& Assets::${asset}() {\n  static const char* const pieces[] = {\n${${asset}_pieces}  };\n  static const std::string whole = [] {\n    std::string out;\n    for (const char* piece : pieces) out += piece;\n    return out;\n  }();\n  return whole;\n}\n")
  endforeach()
  # placer.wasm is bytes, not text (DS-1349): an array of them, which no literal's cap limits and a NUL does not cut
  file(READ ${dir}/placer.wasm placer HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," placer "${placer}")
  string(REGEX REPLACE "((0x..,){24})" "\\1\n" placer "${placer}")
  string(APPEND body
         "const std::string& Assets::placer() {\n  static const unsigned char bytes[] = {\n${placer}};\n  static const std::string whole(reinterpret_cast<const char*>(bytes), sizeof bytes);\n  return whole;\n}\n")
  string(APPEND body "}  // namespace viewer\n}  // namespace core\n}  // namespace drift\n")
  set(source ${CMAKE_CURRENT_BINARY_DIR}/generated/drift/core/viewer/Assets.cpp)
  file(WRITE ${source}.in "${body}")
  configure_file(${source}.in ${source} COPYONLY)
  set_property(
    DIRECTORY
    APPEND
    PROPERTY CMAKE_CONFIGURE_DEPENDS ${dir}/scene.html ${dir}/walkplayer.js ${dir}/walk.js ${dir}/drawings.js
             ${dir}/globalmap.js ${dir}/film.js ${dir}/delta.js ${dir}/deltatab.js ${dir}/placer.wasm)
  set(${out_source}
      ${source}
      PARENT_SCOPE)
endfunction()
