#include <ktmcore/version.hpp>

int main() {
    return ktmcore::api_version() == 1 ? 0 : 1;
}
