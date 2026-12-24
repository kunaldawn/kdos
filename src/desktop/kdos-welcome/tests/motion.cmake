# SPDX-FileCopyrightText: 2026 Kunal Dawn <kunal.dawn@gmail.com>
# SPDX-License-Identifier: MIT
#
# Reduced motion off must take AnimationDurationFactor out of the person's
# kdeglobals, so the shipped factor applies again. `kwriteconfig6 --delete`
# cannot: with the key set lower in the cascade, KConfig writes a `[$d]`
# mask, which hides the shipped value and leaves KDE's own 1.0. So a page
# switches it only through `kdos toggle reduced-motion on|off`, which edits
# the file itself, and no page runs a `--delete`.
#
#   cmake -D PAGES=<extra-pages> -P motion.cmake

file(GLOB pages "${PAGES}/*.qml" "${PAGES}/kdos/*.qml")
if(NOT pages)
    message(FATAL_ERROR "no pages under ${PAGES}")
endif()
set(switches 0)
foreach(p IN LISTS pages)
    file(READ "${p}" qml)
    if(qml MATCHES "--delete")
        message(FATAL_ERROR "${p} runs kwriteconfig6 --delete")
    endif()
    if(qml MATCHES "writeConfig\\(\"kdeglobals\", \"KDE\", \"AnimationDurationFactor\"")
        message(FATAL_ERROR "${p} writes AnimationDurationFactor itself")
    endif()
    string(REGEX MATCHALL "\"kdos\", \"toggle\", \"reduced-motion\"" hits "${qml}")
    list(LENGTH hits n)
    math(EXPR switches "${switches} + ${n}")
endforeach()
if(NOT switches EQUAL 2)
    message(FATAL_ERROR "${switches} reduced-motion switches run `kdos toggle reduced-motion`, not 2")
endif()
