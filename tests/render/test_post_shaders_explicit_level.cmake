cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED MU_SHADER_DIR)
    message(FATAL_ERROR "MU_SHADER_DIR must be set")
endif()
get_filename_component(MU_SHADER_DIR "${MU_SHADER_DIR}" ABSOLUTE)

# Post-processing passes read single-mip render targets, so they sample level 0 explicitly. An implicit-derivative
# sample is only legal in uniform control flow, which WebGPU enforces and naga does not check. Every post_*.hlsl is
# checked together with the files it includes, from the shader folder, roles/ and each variant's folder.
file(GLOB post_shaders "${MU_SHADER_DIR}/post_*.hlsl")
list(LENGTH post_shaders post_shader_count)
if(post_shader_count EQUAL 0)
    message(FATAL_ERROR "No post_*.hlsl shaders found in ${MU_SHADER_DIR}")
endif()

set(derivative_pattern
    "\\.Sample(Bias|Grad|Cmp)?[ \t]*\\(|(^|[^A-Za-z0-9_])(ddx|ddy|ddx_fine|ddy_fine|ddx_coarse|ddy_coarse|fwidth)[ \t]*\\(")
set(offenders "")
set(checked "")
set(queue ${post_shaders})
while(queue)
    list(POP_FRONT queue file)
    if(file IN_LIST checked)
        continue()
    endif()
    list(APPEND checked "${file}")
    file(READ "${file}" source)
    if(source MATCHES "${derivative_pattern}")
        file(RELATIVE_PATH name "${MU_SHADER_DIR}" "${file}")
        list(APPEND offenders "${name}")
    endif()
    string(REGEX MATCHALL "#include[ \t]+\"[^\"]+\"" includes "${source}")
    foreach(include IN LISTS includes)
        string(REGEX REPLACE "#include[ \t]+\"([^\"]+)\"" "\\1" included "${include}")
        file(GLOB candidates "${MU_SHADER_DIR}/${included}" "${MU_SHADER_DIR}/roles/${included}"
             "${MU_SHADER_DIR}/variants/*/${included}")
        list(APPEND queue ${candidates})
    endforeach()
endwhile()
if(offenders)
    message(FATAL_ERROR "Post-processing shaders and their includes must use SampleLevel and no derivatives: ${offenders}")
endif()
