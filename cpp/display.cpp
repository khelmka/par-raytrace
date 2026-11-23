// Standard library includes
#include <vector>

// Project includes
#include "control_window.h"
#include "lighting_window.h"
#include "imgui_manager.h"
#include "viewport_window.h"

std::vector<unsigned char> image_buffer;
size_t s_exp = 8;

extern int main(int argc, char **argv);