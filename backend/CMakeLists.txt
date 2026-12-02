cmake_minimum_required(VERSION 3.20)
project(RotaVocacional VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(MSVC)
  add_compile_options(/utf-8 /W3 /bigobj)
  add_compile_definitions(_WIN32_WINNT=0x0A00 NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra)
endif()

# ---------------------------------------------------------------- dependencias
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Crow CONFIG REQUIRED)
find_package(MySQLClient REQUIRED)          # cmake/FindMySQLClient.cmake

find_package(unofficial-sodium CONFIG QUIET) # vcpkg (Windows)
if(TARGET unofficial-sodium::sodium)
  set(ROTA_SODIUM_TARGET unofficial-sodium::sodium)
else()                                       # Linux / macOS (libsodium-dev)
  find_path(SODIUM_INCLUDE_DIR sodium.h REQUIRED)
  find_library(SODIUM_LIBRARY NAMES sodium libsodium REQUIRED)
  add_library(rota_sodium UNKNOWN IMPORTED)
  set_target_properties(rota_sodium PROPERTIES
    IMPORTED_LOCATION "${SODIUM_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_INCLUDE_DIR}")
  set(ROTA_SODIUM_TARGET rota_sodium)
endif()

# ------------------------------------------- biblioteca de regras (sem rede/BD)
# Tudo que pode ser testado sem MySQL e sem servidor HTTP.
add_library(rota_logic STATIC
  src/utils/Crypto.cpp
  src/utils/Jwt.cpp
  src/utils/Validation.cpp
  src/services/VocationalAffinityService.cpp)
target_include_directories(rota_logic PUBLIC src)
target_link_libraries(rota_logic PUBLIC nlohmann_json::nlohmann_json ${ROTA_SODIUM_TARGET})

# ------------------------------------------------------------------ servidor
add_executable(rota_server
  src/main.cpp
  src/config/database.cpp
  src/utils/Env.cpp
  src/utils/Responses.cpp
  src/dtos/RequestDtos.cpp
  src/dtos/ResponseDtos.cpp
  src/middlewares/AuthGuard.cpp
  src/repositories/UserRepository.cpp
  src/repositories/QuestionnaireRepository.cpp
  src/repositories/AnswerRepository.cpp
  src/repositories/AffinityRepository.cpp
  src/repositories/ResultRepository.cpp
  src/repositories/ProfessionRepository.cpp
  src/services/AuthService.cpp
  src/services/UserService.cpp
  src/services/QuestionnaireService.cpp
  src/services/ResultService.cpp
  src/services/ProfessionService.cpp
  src/controllers/AuthController.cpp
  src/controllers/UserController.cpp
  src/controllers/QuestionnaireController.cpp
  src/controllers/ResultController.cpp
  src/controllers/ProfessionController.cpp
  src/controllers/SystemController.cpp
  src/routes/Routes.cpp)
target_include_directories(rota_server PRIVATE src)
target_link_libraries(rota_server PRIVATE rota_logic Crow::Crow MySQL::Client)

# No Windows a libmysql.dll precisa ficar ao lado do executavel.
if(WIN32 AND MYSQL_RUNTIME_DLL)
  add_custom_command(TARGET rota_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${MYSQL_RUNTIME_DLL}" "$<TARGET_FILE_DIR:rota_server>")
endif()

# -------------------------------------------------------------------- testes
enable_testing()
add_executable(rota_tests
  tests/test_main.cpp
  tests/test_affinity.cpp
  tests/test_security.cpp)
target_include_directories(rota_tests PRIVATE tests)
target_link_libraries(rota_tests PRIVATE rota_logic)
add_test(NAME rota_tests COMMAND rota_tests)
