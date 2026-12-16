# SPDX-FileCopyrightText: 2026 Kunal Dawn <kunal.dawn@gmail.com>
# SPDX-License-Identifier: MIT
#
# Radio buttons that share a parent are one exclusive group unless a
# ButtonGroup says otherwise: on the Look page the ground's three and Phosphor
# mode's two presets sit in one FormLayout, so each radio must name its own
# group, or checking Dark unchecks Subtle. Each radio's block names the group
# of the property it reads.
#
#   cmake -D PAGE=<extra-pages/10-Look.qml> -P radiogroups.cmake

if(NOT EXISTS "${PAGE}")
    message(FATAL_ERROR "no page at ${PAGE}")
endif()
file(READ "${PAGE}" text)
string(REPLACE ";" "," text "${text}")
string(REPLACE "QQC2.RadioButton {" ";" blocks "${text}")
list(POP_FRONT blocks)
list(LENGTH blocks n)
if(n EQUAL 0)
    message(FATAL_ERROR "no RadioButton in ${PAGE}")
endif()
set(ground 0)
set(preset 0)
foreach(b IN LISTS blocks)
    string(FIND "${b}" "\n            }" end)
    string(SUBSTRING "${b}" 0 ${end} b)
    if(b MATCHES "page\\.mode ===")
        if(NOT b MATCHES "QQC2\\.ButtonGroup\\.group: groundGroup")
            message(FATAL_ERROR "a ground radio is not in groundGroup:\n${b}")
        endif()
        math(EXPR ground "${ground} + 1")
    elseif(b MATCHES "page\\.phosphorPreset ===")
        if(NOT b MATCHES "QQC2\\.ButtonGroup\\.group: presetGroup")
            message(FATAL_ERROR "a preset radio is not in presetGroup:\n${b}")
        endif()
        math(EXPR preset "${preset} + 1")
    else()
        message(FATAL_ERROR "a radio reads neither the ground nor the preset:\n${b}")
    endif()
endforeach()
if(NOT ground EQUAL 3 OR NOT preset EQUAL 2)
    message(FATAL_ERROR "${ground} ground and ${preset} preset radios, not 3 and 2")
endif()
