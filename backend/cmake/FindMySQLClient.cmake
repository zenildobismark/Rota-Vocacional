# Localiza a biblioteca cliente C do MySQL 8 (mysql.h + libmysqlclient / libmysql).
# Dica (Windows): defina -DMYSQL_ROOT_DIR="C:/Program Files/MySQL/MySQL Server 8.0"
set(_hints "${MYSQL_ROOT_DIR}" "$ENV{MYSQL_ROOT_DIR}"
    "C:/Program Files/MySQL/MySQL Server 8.4"
    "C:/Program Files/MySQL/MySQL Server 8.0")

find_path(MYSQL_INCLUDE_DIR NAMES mysql.h
  HINTS ${_hints} PATH_SUFFIXES include include/mysql mysql)
find_library(MYSQL_LIBRARY NAMES libmysql mysqlclient libmysqlclient
  HINTS ${_hints} PATH_SUFFIXES lib lib64 lib/opt "lib/x86_64-linux-gnu")

if(WIN32)
  find_file(MYSQL_RUNTIME_DLL NAMES libmysql.dll HINTS ${_hints} PATH_SUFFIXES lib bin)
endif()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(MySQLClient DEFAULT_MSG MYSQL_LIBRARY MYSQL_INCLUDE_DIR)

if(MySQLClient_FOUND AND NOT TARGET MySQL::Client)
  add_library(MySQL::Client UNKNOWN IMPORTED)
  set_target_properties(MySQL::Client PROPERTIES
    IMPORTED_LOCATION "${MYSQL_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${MYSQL_INCLUDE_DIR}")
endif()
