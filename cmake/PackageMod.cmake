# Packages the built library and manifest.android.json into <BASE_NAME>.mcmod and a byte-identical
# <BASE_NAME>.levipack (both are ZIP archives). Invoked from CMakeLists.txt with cmake -P.
#
# Inputs: LIBRARY MANIFEST OUT_DIR BASE_NAME [BUNDLE_MINSA MINSA_LIB_DIR]

foreach(var LIBRARY MANIFEST OUT_DIR BASE_NAME)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "PackageMod.cmake: ${var} is required")
    endif()
endforeach()

get_filename_component(library_name "${LIBRARY}" NAME)

# The manifest entry must name the library that was actually built.
file(READ "${MANIFEST}" manifest_text)
string(JSON entry GET "${manifest_text}" entry)
if(NOT entry STREQUAL library_name)
    message(FATAL_ERROR "manifest entry '${entry}' does not match built library '${library_name}'")
endif()

set(stage "${OUT_DIR}/package/DynamicPlayerHeads")
file(REMOVE_RECURSE "${OUT_DIR}/package")
file(MAKE_DIRECTORY "${stage}")
file(COPY_FILE "${LIBRARY}" "${stage}/${library_name}")
file(COPY_FILE "${MANIFEST}" "${stage}/manifest.json")
set(entries "${library_name}" "manifest.json")

if(BUNDLE_MINSA)
    foreach(lib libminsa.so libfmod.so)
        file(COPY_FILE "${MINSA_LIB_DIR}/${lib}" "${stage}/${lib}")
        list(APPEND entries "${lib}")
    endforeach()
endif()

set(mcmod   "${OUT_DIR}/${BASE_NAME}.mcmod")
set(levipack "${OUT_DIR}/${BASE_NAME}.levipack")
file(REMOVE "${mcmod}" "${levipack}")

# The archive is written as .zip (cmake picks the format by option, not extension), then renamed.
set(zipfile "${OUT_DIR}/${BASE_NAME}.zip")
file(REMOVE "${zipfile}")
execute_process(
    COMMAND ${CMAKE_COMMAND} -E tar cf "${zipfile}" --format=zip -- ${entries}
    WORKING_DIRECTORY "${stage}"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "could not create ${zipfile}")
endif()
file(RENAME "${zipfile}" "${mcmod}")
file(COPY_FILE "${mcmod}" "${levipack}")
message(STATUS "packaged: ${mcmod} (+ .levipack)")
