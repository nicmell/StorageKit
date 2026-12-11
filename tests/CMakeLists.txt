find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_localbackend tst_localbackend.cpp)
target_link_libraries(tst_localbackend PRIVATE StorageKit::StorageKit Qt6::Test)

if(ANDROID)
    set(apk_dir ${CMAKE_CURRENT_BINARY_DIR}/android-build)
    add_test(NAME tst_localbackend
        COMMAND ${QT_HOST_PATH}/bin/androidtestrunner
            --path ${apk_dir}
            --adb ${ANDROID_SDK_ROOT}/platform-tools/adb
            --make "${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target tst_localbackend_make_apk"
            --apk ${apk_dir}/tst_localbackend.apk)
else()
    add_test(NAME tst_localbackend COMMAND tst_localbackend)
endif()
