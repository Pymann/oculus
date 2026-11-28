namespace example {

enum class Mode : int {
    idle,
    busy
};

}  // namespace example

extern "C" {
enum c_status : int { c_ok, c_fail };
}
