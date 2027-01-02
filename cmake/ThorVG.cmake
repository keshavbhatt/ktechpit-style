# ThorVG, the engine behind MovingDrawing, from third_party/thorvg.
# Its own build needs Meson; this one only needs the compiler the app is built with. After taking a
# new version: compare this list with its meson.build files, and the version in thorvg/config.h.
set(KSTYLE_THORVG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/thorvg)

# The release replaces the global operator new and delete, for the whole app it is linked into, Qt
# included. They were taken out of our copy; a new version must lose them too.
file(STRINGS ${KSTYLE_THORVG_DIR}/src/renderer/tvgInitializer.cpp KSTYLE_THORVG_ALLOCATOR REGEX "operator (new|delete)")
if(KSTYLE_THORVG_ALLOCATOR)
    message(FATAL_ERROR "Take the global operator new and delete out of ThorVG's tvgInitializer.cpp (third_party/README.md)")
endif()

add_library(ktechpit_style_thorvg STATIC
    ${KSTYLE_THORVG_DIR}/src/bindings/capi/tvgCapi.cpp
    ${KSTYLE_THORVG_DIR}/src/common/tvgArray.cpp
    ${KSTYLE_THORVG_DIR}/src/common/tvgCompressor.cpp
    ${KSTYLE_THORVG_DIR}/src/common/tvgMath.cpp
    ${KSTYLE_THORVG_DIR}/src/common/tvgStr.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieAnimation.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieBuilder.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieExpressions.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieInterpolator.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieLoader.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieModel.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieModifier.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieParser.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieParserHandler.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/lottie/tvgLottieProperty.cpp
    ${KSTYLE_THORVG_DIR}/src/modules/raw/tvgRawLoader.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwBlendOp.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwFill.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwImage.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwMemPool.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwPostEffect.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwRaster.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwRasterCore.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwRasterSimd.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwRenderer.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwRle.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwShape.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwStroke.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine/tvgSwUtil.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgAccessor.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgAnimation.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgCanvas.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgFill.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgInitializer.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgLoaderMgr.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgPaint.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgPicture.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgRender.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgSaver.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgScene.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgShape.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgTaskScheduler.cpp
    ${KSTYLE_THORVG_DIR}/src/renderer/tvgText.cpp
)
set_target_properties(ktechpit_style_thorvg PROPERTIES
    AUTOMOC OFF
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_VISIBILITY_PRESET hidden
    POSITION_INDEPENDENT_CODE ON
)
target_include_directories(ktechpit_style_thorvg SYSTEM PUBLIC ${KSTYLE_THORVG_DIR}/src/bindings/capi)
target_include_directories(ktechpit_style_thorvg PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/thorvg
    ${KSTYLE_THORVG_DIR}/inc
    ${KSTYLE_THORVG_DIR}/src/common
    ${KSTYLE_THORVG_DIR}/src/renderer
    ${KSTYLE_THORVG_DIR}/src/renderer/cpu_engine
    ${KSTYLE_THORVG_DIR}/src/modules/lottie
    ${KSTYLE_THORVG_DIR}/src/modules/raw
)
target_compile_definitions(ktechpit_style_thorvg PUBLIC TVG_STATIC)
if(WIN32)
    target_compile_definitions(ktechpit_style_thorvg PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()
# Somebody else's code: its warnings are not ours to fix.
if(MSVC)
    target_compile_options(ktechpit_style_thorvg PRIVATE /W0)
else()
    target_compile_options(ktechpit_style_thorvg PRIVATE -w -fno-exceptions -fno-rtti)
endif()
