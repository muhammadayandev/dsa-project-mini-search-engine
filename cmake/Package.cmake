# Collects everything the desktop application needs into one folder and a zip, then starts
# the packaged program to check it. Run it with:
#
#     cmake --build --preset release --target portable
#
# windeployqt is not used, because it leaves out the libraries that Qt from MSYS2 needs
# itself (ICU, HarfBuzz, FreeType and others).

cmake_policy(VERSION 3.25)
set(name "MiniSearchEngine-${VERSION}")
set(package "${OUTPUT}/${name}")
file(REMOVE_RECURSE "${package}")
file(REMOVE "${OUTPUT}/${name}.zip")
file(MAKE_DIRECTORY "${package}/plugins/platforms")

# ------------------------------------------------------------------- the program
file(COPY "${PROGRAM}" DESTINATION "${package}")
get_filename_component(program_name "${PROGRAM}" NAME)
execute_process(COMMAND "${STRIP}" "${package}/${program_name}" COMMAND_ERROR_IS_FATAL ANY)

set(platform_plugin "${PLUGINS}/platforms/qwindows.dll")
if(NOT EXISTS "${platform_plugin}")
    message(FATAL_ERROR "Qt's Windows plugin was not found: ${platform_plugin}")
endif()
file(COPY "${platform_plugin}" DESTINATION "${package}/plugins/platforms")
file(WRITE "${package}/qt.conf" "[Paths]\nPrefix = .\nPlugins = plugins\n")

# --------------------------------------------------------------- libraries it needs
# Everything that comes with the compiler or Qt is packaged; the rest belongs to Windows
set(waiting "${package}/${program_name}" "${package}/plugins/platforms/qwindows.dll")
set(libraries "")
while(waiting)
    list(POP_FRONT waiting file)
    execute_process(COMMAND "${OBJDUMP}" -p "${file}" OUTPUT_VARIABLE description COMMAND_ERROR_IS_FATAL ANY)
    string(REGEX MATCHALL "DLL Name: [^\r\n]+" entries "${description}")
    foreach(entry IN LISTS entries)
        string(REPLACE "DLL Name: " "" library "${entry}")
        string(STRIP "${library}" library)
        if(library IN_LIST libraries)
            continue()
        endif()
        foreach(folder IN LISTS LIBRARY_FOLDERS)
            if(EXISTS "${folder}/${library}")
                file(COPY "${folder}/${library}" DESTINATION "${package}")
                list(APPEND libraries "${library}")
                list(APPEND waiting "${package}/${library}")
                break()
            endif()
        endforeach()
    endforeach()
endwhile()
list(LENGTH libraries library_count)
if(NOT "Qt6Core.dll" IN_LIST libraries)
    message(FATAL_ERROR "Qt6Core.dll was not found in: ${LIBRARY_FOLDERS}")
endif()

# ----------------------------------------------- documents, without the search history
file(COPY "${SOURCE}/data/doc_list.txt" "${SOURCE}/data/docs" DESTINATION "${package}/data")

# --------------------------------------------------------------------------- licences
# MSYS2 records which package each library belongs to and where its licence is
file(COPY "${SOURCE}/gui/resources/fonts/Inter-LICENSE.txt" DESTINATION "${package}/licenses")
set(overview "")
file(GLOB records "${PACMAN}/*/files")
set(unknown ${libraries})
foreach(record IN LISTS records)
    file(READ "${record}" contents)
    set(owned "")
    foreach(library IN LISTS unknown)
        string(FIND "${contents}" "/bin/${library}\n" position)
        if(NOT position EQUAL -1)
            list(APPEND owned "${library}")
        endif()
    endforeach()
    if(NOT owned)
        continue()
    endif()
    list(REMOVE_ITEM unknown ${owned})
    get_filename_component(record_folder "${record}" DIRECTORY)
    get_filename_component(msys_package "${record_folder}" NAME)
    list(JOIN owned ", " owned_text)
    string(APPEND overview "${msys_package}\r\n    ${owned_text}\r\n")
    string(REGEX MATCHALL "[^\r\n]*share/licenses/[^\r\n]*[^/\r\n]" licences "${contents}")
    foreach(licence IN LISTS licences)
        if(EXISTS "${MSYS}/${licence}" AND NOT IS_DIRECTORY "${MSYS}/${licence}")
            file(COPY "${MSYS}/${licence}" DESTINATION "${package}/licenses/${msys_package}")
        endif()
    endforeach()
endforeach()
if(unknown)
    list(JOIN unknown ", " unknown_text)
    message(WARNING "No licence was found for: ${unknown_text}")
endif()
string(REPLACE "\n" "\r\n" introduction
"Mini Search Engine uses the libraries below. Their licence texts are in this folder.

Qt ${QT_VERSION} is used under the GNU Lesser General Public License, version 3. It is not
modified and is linked dynamically: the Qt6*.dll files can be replaced by your own build.
Its source code: https://github.com/qt/qtbase/tree/v${QT_VERSION}

The typeface Inter is used under the SIL Open Font License 1.1.

The source code of all packages: https://packages.msys2.org

")
file(WRITE "${package}/licenses/README.txt" "${introduction}${overview}")

string(REPLACE "\n" "\r\n" readme
"Mini Search Engine ${VERSION}

Start MiniSearchEngine.exe. Nothing has to be installed.

Keep the files in this folder together, and keep the folder somewhere you can write to,
for example in Documents. Your documents, the index and your search history are stored in
the folder \"data\".

It needs 64-bit Windows 10 (version 1809 or newer) or Windows 11.

If Windows shows \"Windows protected your PC\", that is because the program is not digitally
signed. Choose \"More info\" and \"Run anyway\" if you trust where you got it from.

If the title bar causes trouble, start the program with --native-title-bar.
")
file(WRITE "${package}/README.txt" "${readme}")

# --------------------------------------------------- start it as on a PC without MSYS2
file(REMOVE_RECURSE "${REPORT}")
file(MAKE_DIRECTORY "${REPORT}")
message(STATUS "Checking the packaged program. Its window opens for a few seconds; please leave it alone.")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env --unset=QT_PLUGIN_PATH --unset=QT_QPA_PLATFORM --unset=QT_QPA_PLATFORM_PLUGIN_PATH
            "PATH=$ENV{SystemRoot}/System32\;$ENV{SystemRoot}"
            ${LAUNCHER} "${package}/${program_name}" --self-check "${REPORT}"
    RESULT_VARIABLE result
    TIMEOUT 180
)
if(EXISTS "${REPORT}/report.txt")
    file(READ "${REPORT}/report.txt" report_text)
    message("${report_text}")
endif()
if(NOT result EQUAL 0)
    message(FATAL_ERROR "The packaged program did not pass its check (${result}). See ${REPORT}")
endif()

# ------------------------------------------------------------------------------- zip
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${name}.zip" --format=zip "${name}"
    WORKING_DIRECTORY "${OUTPUT}" COMMAND_ERROR_IS_FATAL ANY)
file(SIZE "${OUTPUT}/${name}.zip" bytes)
math(EXPR megabytes "${bytes} / 1048576")
message(STATUS "Packaged with ${library_count} libraries")
message(STATUS "Folder: ${package}")
message(STATUS "Zip:    ${OUTPUT}/${name}.zip (${megabytes} MB)")
