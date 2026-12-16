# Sanitizers : appliqués à TOUT le projet (y compris aux cibles générées par Qt),
# sinon l'éditeur de liens refuse de mélanger objets instrumentés et non instrumentés.
if(ZW_ENABLE_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address /Zi)
        add_link_options(/INCREMENTAL:NO)
    else()
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# Options de compilation communes à toutes les cibles ZipWonder.
function(zw_apply_compiler_options target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus /EHsc)
        # C4702 (code inatteignable) se déclenche dans les en-têtes de Qt quand MSVC compile
        # le code généré par qmlcachegen. Ce n'est pas notre code : on le coupe, seul.
        target_compile_options(${target} PRIVATE /wd4702)
        if(ZW_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        if(ZW_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
    # Interdit les conversions implicites de chaînes, source de bogues d'encodage.
    target_compile_definitions(${target} PRIVATE
        QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII QT_NO_NARROWING_CONVERSIONS_IN_CONNECT)
endfunction()
