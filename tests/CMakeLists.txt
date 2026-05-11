# Tests CMakeLists.txt

# Enable testing
enable_testing()

# Add test executable
add_executable(test_hash_table test_hash_table.cpp)
target_link_libraries(test_hash_table cache_server_lib pthread)

# Add test
add_test(NAME test_hash_table COMMAND test_hash_table)

# Add more tests here
# add_executable(test_skip_list test_skip_list.cpp)
# target_link_libraries(test_skip_list cache_server_lib pthread)
# add_test(NAME test_skip_list COMMAND test_skip_list)
