# CMake generated Testfile for 
# Source directory: /Users/meiqiaowen/Documents/project/mini-search-engine
# Build directory: /Users/meiqiaowen/Documents/project/mini-search-engine/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(test_trie "/Users/meiqiaowen/Documents/project/mini-search-engine/build/test_trie")
set_tests_properties(test_trie PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;57;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
add_test(test_posting_list "/Users/meiqiaowen/Documents/project/mini-search-engine/build/test_posting_list")
set_tests_properties(test_posting_list PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;57;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
add_test(test_bm25 "/Users/meiqiaowen/Documents/project/mini-search-engine/build/test_bm25")
set_tests_properties(test_bm25 PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;57;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
add_test(test_tokenizer "/Users/meiqiaowen/Documents/project/mini-search-engine/build/test_tokenizer")
set_tests_properties(test_tokenizer PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;57;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
add_test(test_query_processor "/Users/meiqiaowen/Documents/project/mini-search-engine/build/test_query_processor")
set_tests_properties(test_query_processor PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;57;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
add_test(test_dynamic_array "/Users/meiqiaowen/Documents/project/mini-search-engine/build/test_dynamic_array")
set_tests_properties(test_dynamic_array PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;57;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
add_test(test_integration "bash" "/Users/meiqiaowen/Documents/project/mini-search-engine/tests/test_integration.sh" "/Users/meiqiaowen/Documents/project/mini-search-engine/build/search_engine" "/Users/meiqiaowen/Documents/project/mini-search-engine/tests/fixtures/integration_corpus.tsv")
set_tests_properties(test_integration PROPERTIES  _BACKTRACE_TRIPLES "/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;60;add_test;/Users/meiqiaowen/Documents/project/mini-search-engine/CMakeLists.txt;0;")
