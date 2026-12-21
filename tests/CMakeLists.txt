# Tests of the game's own types: strings, data values and dates, images and colours, the parsers
# of the text formats, the files of sections and values, JSON, CD images, the hash that checks
# downloads, the mission's steps, the units' contact spheres, their arrival at a point, the order
# slots' break conditions and the vector font

# util::String, txt::Value and util::DateTime
add_executable(stringtest
    stringtest.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
    ${PROJECT_SOURCE_DIR}/src/util/datetime.cpp
    ${PROJECT_SOURCE_DIR}/src/txt/value.cpp
)
target_include_directories(stringtest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME string COMMAND stringtest)

# gfx::Image and the colours of gfx/rgb.h
add_executable(imagetest
    imagetest.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/colortable.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/image.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/rgb.cpp
    ${PROJECT_SOURCE_DIR}/src/util/datapath.cpp
    ${PROJECT_SOURCE_DIR}/src/util/error.cpp
    ${PROJECT_SOURCE_DIR}/src/util/file.cpp
    ${PROJECT_SOURCE_DIR}/src/util/path.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
)
target_include_directories(imagetest PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_include_directories(imagetest SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/3rdparty/stb)
add_test(NAME image COMMAND imagetest)

# util::Sha256
add_executable(sha256test
    sha256test.cpp
    ${PROJECT_SOURCE_DIR}/src/util/sha256.cpp
    ${PROJECT_SOURCE_DIR}/src/util/path.cpp
)
target_include_directories(sha256test PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME sha256 COMMAND sha256test)

# the parsers of txt/parse.hpp
add_executable(parsetest
    parsetest.cpp
    ${PROJECT_SOURCE_DIR}/src/txt/parse.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
)
target_include_directories(parsetest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME parse COMMAND parsetest)

# txt::DesFile, the game data's files of sections and values
add_executable(desfiletest
    desfiletest.cpp
    ${PROJECT_SOURCE_DIR}/src/txt/desfile.cpp
    ${PROJECT_SOURCE_DIR}/src/txt/parse.cpp
    ${PROJECT_SOURCE_DIR}/src/txt/stringtable.cpp
    ${PROJECT_SOURCE_DIR}/src/txt/value.cpp
    ${PROJECT_SOURCE_DIR}/src/util/datapath.cpp
    ${PROJECT_SOURCE_DIR}/src/util/datetime.cpp
    ${PROJECT_SOURCE_DIR}/src/util/path.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
)
target_include_directories(desfiletest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME desfile COMMAND desfiletest)

# util::Json
add_executable(jsontest
    jsontest.cpp
    ${PROJECT_SOURCE_DIR}/src/util/json.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
)
target_include_directories(jsontest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME json COMMAND jsontest)

# util::CdImage
add_executable(cdimagetest
    cdimagetest.cpp
    ${PROJECT_SOURCE_DIR}/src/util/cdimage.cpp
    ${PROJECT_SOURCE_DIR}/src/util/path.cpp
)
target_include_directories(cdimagetest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME cdimage COMMAND cdimagetest)

# hud::CockpitPaint with a kit of data/3D-cockpits/kits
find_package(Threads REQUIRED)
add_executable(cockpitpainttest
    cockpitpainttest.cpp
    ${PROJECT_SOURCE_DIR}/src/hud/cockpitpaint.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/glbmodel.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/colortable.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/image.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/rgb.cpp
    ${PROJECT_SOURCE_DIR}/src/util/datapath.cpp
    ${PROJECT_SOURCE_DIR}/src/util/error.cpp
    ${PROJECT_SOURCE_DIR}/src/util/file.cpp
    ${PROJECT_SOURCE_DIR}/src/util/json.cpp
    ${PROJECT_SOURCE_DIR}/src/util/path.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
)
target_include_directories(cockpitpainttest PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_include_directories(cockpitpainttest SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/3rdparty/stb)
target_compile_definitions(cockpitpainttest PRIVATE VERTIGO_KITS_DIR="${PROJECT_SOURCE_DIR}/data/3D-cockpits/kits")
target_link_libraries(cockpitpainttest Threads::Threads)
if(TARGET glm::glm-header-only)
    target_link_libraries(cockpitpainttest glm::glm-header-only)
elseif(TARGET glm::glm)
    target_link_libraries(cockpitpainttest glm::glm)
endif()
add_test(NAME cockpitpaint COMMAND cockpitpainttest)

# fight::StepClock and fight::poseAhead: the mission's steps and the frames between them
add_executable(steptest steptest.cpp)
target_include_directories(steptest PRIVATE ${PROJECT_SOURCE_DIR}/src)
if(TARGET glm::glm-header-only)
    target_link_libraries(steptest glm::glm-header-only)
elseif(TARGET glm::glm)
    target_link_libraries(steptest glm::glm)
endif()
add_test(NAME step COMMAND steptest)

# fight::sphereContact: two units that meet as spheres
add_executable(contacttest contacttest.cpp)
target_include_directories(contacttest PRIVATE ${PROJECT_SOURCE_DIR}/src)
if(TARGET glm::glm-header-only)
    target_link_libraries(contacttest glm::glm-header-only)
elseif(TARGET glm::glm)
    target_link_libraries(contacttest glm::glm)
endif()
add_test(NAME contact COMMAND contacttest)

# fight::hasArrived tells when a unit has arrived at the point of an order.
add_executable(arrivaltest arrivaltest.cpp)
target_include_directories(arrivaltest PRIVATE ${PROJECT_SOURCE_DIR}/src)
if(TARGET glm::glm-header-only)
    target_link_libraries(arrivaltest glm::glm-header-only)
elseif(TARGET glm::glm)
    target_link_libraries(arrivaltest glm::glm)
endif()
add_test(NAME arrival COMMAND arrivaltest)

# fight::conditionOutcome and fight::BreakCondition tell when an order slot's break condition ends it.
add_executable(breakconditiontest breakconditiontest.cpp)
target_include_directories(breakconditiontest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME breakcondition COMMAND breakconditiontest)

# fight::startDefence gives a unit's armour and energy defence at the start of a mission.
add_executable(defencetest defencetest.cpp)
target_include_directories(defencetest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME defence COMMAND defencetest)

# gfx::VectorFont, the large silver font redrawn as vectors
add_executable(vectorfonttest
    vectorfonttest.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/colortable.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/image.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/rgb.cpp
    ${PROJECT_SOURCE_DIR}/src/gfx/vectorfont.cpp
    ${PROJECT_SOURCE_DIR}/src/util/datapath.cpp
    ${PROJECT_SOURCE_DIR}/src/util/error.cpp
    ${PROJECT_SOURCE_DIR}/src/util/file.cpp
    ${PROJECT_SOURCE_DIR}/src/util/json.cpp
    ${PROJECT_SOURCE_DIR}/src/util/path.cpp
    ${PROJECT_SOURCE_DIR}/src/util/string.cpp
)
target_include_directories(vectorfonttest PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_include_directories(vectorfonttest SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/3rdparty/stb)
add_test(NAME vectorfont COMMAND vectorfonttest)

# fight::cellHeight and fight::cellSlope give the ground inside one cell of the height map.
add_executable(groundshapetest groundshapetest.cpp)
target_include_directories(groundshapetest PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME groundshape COMMAND groundshapetest)
