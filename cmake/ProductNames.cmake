# The names people see come from product-names.json at the repository root, one entry per product type id.
# Changing a name is an edit there and a rebuild: the plugin and its files, the panel title, the rack and
# the release zips all read it. Type ids, plugin codes and CLAP ids are separate and do not change, so
# saved projects and racks still find a renamed plugin.
#   name         the plugin's name, its file name and its preset folder
#   panelTitle   printed on the panel, with panelLine1 and panelLine2 beside it (may be empty)
#   formerName   the name before this one, so presets saved under it are carried over (may be empty)
set(OMEGA_NAMES_FILE "${CMAKE_SOURCE_DIR}/product-names.json")
set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${OMEGA_NAMES_FILE}")
file(READ "${OMEGA_NAMES_FILE}" OMEGA_NAMES_JSON)

# The generated header holds one omega::ProductInfo per product: omega::products::<type id>.
string(JSON _count LENGTH "${OMEGA_NAMES_JSON}")
math(EXPR _last "${_count} - 1")
set(_header "#pragma once\n// Generated from product-names.json; edit that file instead.\n#include <Plugin/ProductInfo.h>\n\nnamespace omega::products\n{\n")
foreach(_i RANGE ${_last})
    string(JSON _id MEMBER "${OMEGA_NAMES_JSON}" ${_i})
    set(_fields "")
    foreach(_key name panelTitle panelLine1 panelLine2 formerName)
        string(JSON _value GET "${OMEGA_NAMES_JSON}" ${_id} ${_key})
        # The name is also a file name, and every value goes into a C++ string.
        if(_value MATCHES "[\"\\\\/:*?<>|;]")
            message(FATAL_ERROR "product-names.json: ${_id}.${_key} has a character a file name cannot hold: ${_value}")
        endif()
        if(_key STREQUAL "name" AND _value STREQUAL "")
            message(FATAL_ERROR "product-names.json: ${_id} has no name")
        endif()
        string(APPEND _fields ", \"${_value}\"")
        if(_key STREQUAL "name")
            string(APPEND _fields ", \"${_id}\"")
        endif()
    endforeach()
    string(SUBSTRING "${_fields}" 2 -1 _fields)
    string(APPEND _header "inline constexpr ProductInfo ${_id} { ${_fields} };\n")
endforeach()
string(APPEND _header "} // namespace omega::products\n")
file(CONFIGURE OUTPUT "${OMEGA_STAMP_DIR}/OmegaProductNames.h" CONTENT "${_header}" @ONLY)

# The product name of a plugin target (omega-<type id>).
function(omega_product_name target out)
    string(REGEX REPLACE "^omega-" "" _id "${target}")
    string(JSON _name GET "${OMEGA_NAMES_JSON}" ${_id} name)
    set(${out} "${_name}" PARENT_SCOPE)
endfunction()
