# Shared compiler settings for every HugeInt target.

function(hugeint_set_project_warnings target)
    if(MSVC)
        set(warnings /W4 /permissive- /w14242 /w14254 /w14263 /w14265 /w14287
                     /w14296 /w14311 /w14545 /w14546 /w14547 /w14549 /w14555
                     /w14619 /w14640 /w14826 /w14905 /w14906 /w14928)
        if(HUGEINT_WARNINGS_AS_ERRORS)
            list(APPEND warnings /WX)
        endif()
    else()
        set(warnings -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
                     -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wunused
                     -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion
                     -Wimplicit-fallthrough)
        if(HUGEINT_WARNINGS_AS_ERRORS)
            list(APPEND warnings -Werror)
        endif()
    endif()
    target_compile_options(${target} PRIVATE ${warnings})
endfunction()

function(hugeint_enable_instrumentation target)
    if(HUGEINT_ENABLE_SANITIZERS AND NOT MSVC)
        target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer
                                                -fno-sanitize-recover=all)
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endif()
    if(HUGEINT_ENABLE_COVERAGE AND NOT MSVC)
        target_compile_options(${target} PUBLIC --coverage -O0 -g)
        target_link_options(${target} PUBLIC --coverage)
    endif()
endfunction()
