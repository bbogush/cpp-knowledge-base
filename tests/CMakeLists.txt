include(FetchContent)

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
  URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# Discovery runs each test binary at build time, under Valgrind in the memcheck preset. Starting a
# large binary under Valgrind can take more than the default 5 s on a busy machine. Pass this as
# DISCOVERY_TIMEOUT to every gtest_discover_tests() call.
set(TEST_DISCOVERY_TIMEOUT 10)
