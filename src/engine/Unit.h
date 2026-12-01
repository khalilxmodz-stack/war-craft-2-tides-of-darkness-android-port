#pragma once
#include <cstdint>
namespace wc2 {
struct Unit { int id{}; int x{},y{}; int targetX{},targetY{}; bool selected{}; bool moving{}; };
}