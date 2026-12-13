# Copyright (c) 2025-present The Bitcoin Core developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or https://opensource.org/license/mit/.

include_guard(GLOBAL)
include(GNUInstallDirs)

function(install_binary_component component)
  cmake_parse_arguments(PARSE_ARGV 1
    IC                          # prefix
    "HAS_MANPAGE;INTERNAL"      # options
    ""                          # one_value_keywords
    ""                          # multi_value_keywords
  )
  set(target_name ${component})
  if(IC_INTERNAL)
    set(runtime_dest ${CMAKE_INSTALL_LIBEXECDIR})
  else()
    set(runtime_dest ${CMAKE_INSTALL_BINDIR})
  endif()
  install(TARGETS ${target_name}
    RUNTIME DESTINATION ${runtime_dest}
    COMPONENT ${component}
  )
  if(INSTALL_MAN AND IC_HAS_MANPAGE)
    # Prefer man page named after the installed binary (OUTPUT_NAME), fall back to target name.
    get_target_property(man_basename ${target_name} OUTPUT_NAME)
    if(NOT man_basename)
      set(man_basename ${target_name})
    endif()
    set(man_page ${PROJECT_SOURCE_DIR}/doc/man/${man_basename}.1)
    if(NOT EXISTS ${man_page})
      set(man_page ${PROJECT_SOURCE_DIR}/doc/man/${target_name}.1)
    endif()
    install(FILES ${man_page}
      DESTINATION ${CMAKE_INSTALL_MANDIR}/man1
      RENAME ${man_basename}.1
      COMPONENT ${component}
    )
  endif()
endfunction()
