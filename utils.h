#include <vector>
#include <cmath>

constexpr float PI = 3.141592653589793;

void make_radial_mesh_area(std::vector<float> &pts, std::vector<unsigned short> &idx, unsigned short n = 32,
                           float r_min = 1.0f, float r_max = 6.0f, float r_step = 0.2f, float r_scale = 1.0f) {
    if (r_min < 1.0f) throw std::invalid_argument("r_min must be >= 1.0");
    pts.insert(pts.end(), {0, 0});
    float offset = 0;
    float r = r_min;
    unsigned short n1 = n * std::floor(r);
    unsigned short i1 = 0;
    unsigned short n0, i0;
    std::vector<int> tmp;  // C++ doesn't like adding unsigned shorts in initializer lists

    while (r <= r_max) {
        n0 = n1;  // previous n
        i0 = i1;  // start of previous n
        n1 = n * std::pow(2.0, std::floor(std::log2(r)));  // current n
        i1 = pts.size() / 2;  // start of current n
        if (n0 == n1) {
            offset += PI / n1;  // offset the next ring if n's are the same
        }
        for (unsigned short p = 0; p < n1; p++) {  // generate the ring by incrementing gamma
            float g = 2 * PI * p / n1 + offset;    // gamma
            // while (g >= 2 * PI) { g -= 2 * PI; }
            pts.insert(pts.end(), {r * r_scale, g});

            if (i0 == 0) {  // inner ring
                if (p != 0) {
                    // previous point, this point, and origin
                    tmp.insert(tmp.end(), {i1 + p - 1, i1 + p, 0});
                }
                if (p == n1 - 1) {
                    // this point, first point, and origin
                    tmp.insert(tmp.end(), {i1 + p, i1, 0});
                }
            } else {
                if (n0 == n1) {  // if equal points, offset triangle strip
                    if (p != 0) {  // for non-first point
                        // previous point, this point, and one from inner ring
                        tmp.insert(tmp.end(), {i1 + p - 1, i1 + p, i0 + p});
                    }
                    if (p != n1 - 1) {  // for non-last point
                        // this point, and two from inner ring
                        tmp.insert(tmp.end(), {i1 + p, i0 + p, i0 + 1 + p});
                    } else {  // for last point (close the loop)
                        // this point, and two from inner ring, but wrapped around
                        tmp.insert(tmp.end(), {i1 + p, i0 + p, i0});
                        // this point, first point, and one from inner ring
                        tmp.insert(tmp.end(), {i1 + p, i1, i0});
                    }
                } else {  // extra points added centered above the previous ring
                    if (p % 2 == 0) {  // centered, this & (next or prev), plus inner
                        if (p != 0) {
                            tmp.insert(tmp.end(), {i0 + p / 2, i1 + p - 1, i1 + p});  // prev & this
                        } else {
                            tmp.insert(tmp.end(), {i0 + p / 2, i1 + p, i1 + n1 - 1});  // this & prev, but wrapped
                        }
                        if (p != n1-1) {
                            tmp.insert(tmp.end(), {i0 + p / 2, i1 + p, i1 + p + 1});  // this & next
                        }
                    } else {  // offset, this, plus two from inner
                        if (p == n1 - 1) {
                            tmp.insert(tmp.end(), {i0, i0 + p / 2, i1 + p});  // wrap inner
                        } else {
                            tmp.insert(tmp.end(), {i0 + p / 2, i0 + p / 2 + 1, i1 + p});
                        }
                    }
                }
            }
        }
        r += r_step;
    }
    for (auto i : tmp) { idx.push_back(i); }
}


void make_radial_mesh_radius(std::vector<float> &pts, std::vector<unsigned short> &idx, unsigned short n = 32,
                             float r_min = 1.0f, float r_max = 6.0f, float r_step = 0.2f, float r_scale = 1.0f) {
    if (r_min < 1.0f) throw std::invalid_argument("r_min must be >= 1.0");
    pts.insert(pts.end(), {0, 0});
    float offset = 0;
    float r = r_min;
    unsigned short i0, i1;
    std::vector<int> tmp;  // C++ doesn't like adding unsigned shorts in initializer lists

    while (r <= r_max) {
        i0 = i1;  // start of previous n
        i1 = pts.size() / 2;  // start of current n
        offset += PI / n;  // offset the next ring
        for (unsigned short p = 0; p < n; p++) {  // generate the ring by incrementing gamma
            float g = 2 * PI * p / n + offset;    // gamma
            // while (g >= 2 * PI) { g -= 2 * PI; }
            pts.insert(pts.end(), {r * r_scale, g});

            if (i1 == 0) {  // inner ring
                if (p != 0) {
                    // previous point, this point, and origin
                    tmp.insert(tmp.end(), {i1 + p - 1, i1 + p, 0});
                }
                if (p == n - 1) {
                    // this point, first point, and origin
                    tmp.insert(tmp.end(), {i1 + p, i1, 0});
                }
            } else {
                // offset triangle strip
                if (p != 0) {  // for non-first point
                    // previous point, this point, and one from inner ring
                    tmp.insert(tmp.end(), {i1 + p - 1, i1 + p, i0 + p});
                }
                if (p != n - 1) {  // for non-last point
                    // this point, and two from inner ring
                    tmp.insert(tmp.end(), {i1 + p, i0 + p, i0 + 1 + p});
                } else {  // for last point (close the loop)
                    // this point, and two from inner ring, but wrapped around
                    tmp.insert(tmp.end(), {i1 + p, i0 + p, i0});
                    // this point, first point, and one from inner ring
                    tmp.insert(tmp.end(), {i1 + p, i1, i0});
                }
            }
        }
        r += r_step * (r / r_min);
    }
    for (auto i : tmp) { idx.push_back(i); }
}
