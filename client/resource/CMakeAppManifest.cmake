# add tinc-game declared manifest on top of what MSVC /MANIFESTDEPENDENCY provides
function(add_app_manifest target_name)
    if(MSVC)
        # ignore MSVC default UAC level to fix link error
        target_link_options(${target_name} PRIVATE "/MANIFESTUAC:NO")
        target_sources(${target_name} PRIVATE ${APP_MANIFEST_MSVC})
    endif()
    if(MINGW)
        target_sources(${target_name} PRIVATE ${APP_MANIFEST_MINGW_RC})
    endif()
endfunction()
