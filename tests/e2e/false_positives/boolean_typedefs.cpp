// OC-0103: a value of a typedef named as a Boolean type (a library's
// cgltf_bool or GLboolean) and the floating-point classifications are
// essentially Boolean; testing an integer count is reported.
#include <cmath>

typedef int cgltf_bool;
typedef unsigned char GLboolean;

struct Node {
    cgltf_bool has_scale;
    GLboolean visible;
    float scale;
    int children;
};

float scale_of(const Node *node) {
    float result = 1.0F;
    if (node->has_scale) {
        result = node->scale;
    }
    if (node->visible && std::isfinite(result)) {
        result = result * 2.0F;
    }
    if (node->children) {
        result = result + 1.0F;
    }
    return result;
}
