AC_ADD_SCRIPT("${CMAKE_CURRENT_LIST_DIR}/src")

AC_ADD_CONFIG_FILE("${CMAKE_CURRENT_LIST_DIR}/conf/mod_dungeon_master.conf.dist")

set_property(
  GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_SOURCES
  "${CMAKE_CURRENT_LIST_DIR}/src/DMGearPolicy.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMScalingPolicy.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMPursuitPolicy.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMAccessPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMGearPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMGearCatalogTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMScalingPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMPursuitPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMAdmissionPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMBossSpawnQueryTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMExpeditionPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMExpeditionPolicy.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMRunPolicy.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMEncounterPolicy.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMEnvironmentDirector.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMMapProfile.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/src/DMMapProfileData.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMEncounterPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMRunPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMGroundAnchorTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMPitEnvironmentPolicyTest.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/tests/DMMapProfileTest.cpp")

set_property(
  GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_INCLUDES
  "${CMAKE_CURRENT_LIST_DIR}/src")
