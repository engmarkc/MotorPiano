cmake_minimum_required(VERSION 3.20)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_VERSION 1)

# 交叉编译工具链
set(CMAKE_C_COMPILER   arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_AR           arm-none-eabi-ar)
set(CMAKE_OBJCOPY      arm-none-eabi-objcopy)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(MotorPiano C ASM)
set(CMAKE_C_STANDARD 11)

enable_language(ASM)
set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp")

# ---- 编译选项 ----
add_compile_options(
    -mcpu=cortex-m3 -mthumb -mthumb-interwork
    -D__CORTEX_M3 -D__thumb2__
    -ffunction-sections -fdata-sections -fno-common -fmessage-length=0
)

if ("${CMAKE_BUILD_TYPE}" STREQUAL "Release")
    add_compile_options(-Ofast)
elseif ("${CMAKE_BUILD_TYPE}" STREQUAL "RelWithDebInfo")
    add_compile_options(-Ofast -g)
elseif ("${CMAKE_BUILD_TYPE}" STREQUAL "MinSizeRel")
    add_compile_options(-Os)
else ()
    add_compile_options(-Og -g)
endif ()

# ---- 目录 ----
set(CORE_DIR       ${CMAKE_SOURCE_DIR}/Core)
set(USER_DIR       ${CMAKE_SOURCE_DIR}/User)
set(DRV_DIR        ${CMAKE_SOURCE_DIR}/Code/Drivers)
set(ALGO_DIR       ${CMAKE_SOURCE_DIR}/Code/Algorithm)
set(CMSIS_DIR      ${CMAKE_SOURCE_DIR}/Libraries/CMSIS)
set(STDPERIPH_DIR  ${CMAKE_SOURCE_DIR}/Libraries/STM32F10x_StdPeriph_Driver)
set(LINKER_SCRIPT  ${CORE_DIR}/Linker/STM32F103C8Tx_FLASH.ld)

# ---- 源文件 ----
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    ${USER_DIR}/*.c
    ${DRV_DIR}/*.c
    ${ALGO_DIR}/*.c
    ${CMSIS_DIR}/*.c
    ${STDPERIPH_DIR}/src/*.c
    ${CORE_DIR}/Startup/*.s
)

# ---- 目标 ----
add_executable(${PROJECT_NAME}.elf ${SOURCES} ${LINKER_SCRIPT})

target_include_directories(${PROJECT_NAME}.elf PRIVATE
    ${USER_DIR}
    ${DRV_DIR}
    ${ALGO_DIR}
    ${CMSIS_DIR}
    ${STDPERIPH_DIR}/inc
)

target_compile_definitions(${PROJECT_NAME}.elf PRIVATE
    USE_STDPERIPH_DRIVER
    STM32F10X_MD
    HSE_VALUE=8000000
    __CORTEX_M3
)

target_link_options(${PROJECT_NAME}.elf PRIVATE
    -Wl,-gc-sections,--print-memory-usage,-Map=${PROJECT_BINARY_DIR}/${PROJECT_NAME}.map
    -mcpu=cortex-m3 -mthumb
    -T${LINKER_SCRIPT}
    -specs=nano.specs
    -specs=nosys.specs
    -u _printf_float
)

# ---- 生成 hex / bin ----
set(HEX_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.hex)
set(BIN_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.bin)

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -Oihex   $<TARGET_FILE:${PROJECT_NAME}.elf> ${HEX_FILE}
    COMMAND ${CMAKE_OBJCOPY} -Obinary $<TARGET_FILE:${PROJECT_NAME}.elf> ${BIN_FILE}
    COMMENT "Generated ${HEX_FILE} and ${BIN_FILE}"
)
