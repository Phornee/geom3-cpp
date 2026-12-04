#include <geom3/geom3.hpp>

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
bool approximately_equal(double left, double right, double tolerance = 1e-9) {
    return std::abs(left - right) <= tolerance;
}

void vector2_tests() {
    const Vector2 a{3.0, 4.0};
    const Vector2 b{1.0, 2.0};

    assert(a.dot(b) == 11.0);
    assert(a.cross(b) == 2.0);
    assert(a.magnitude_squared() == 25.0);
    assert(a.magnitude() == 5.0);
    assert((a.normalized() == Vector2{0.6, 0.8}));
    assert(a.distance(b) == std::sqrt(8.0));
    assert((a.project(b) == Vector2{1.32, 1.76}));
    assert((Vector2{1.0, -1.0}.reflect(Vector2::up) == Vector2{1.0, 1.0}));
    assert(Vector2::zero.normalized() == Vector2::zero);
    assert((Vector2::left == Vector2{-1.0, 0.0}));
    assert((2.0 * Vector2{1.0, 3.0} == Vector2{2.0, 6.0}));
    assert(((Vector2{1.0, 2.0} + Vector2{3.0, 4.0}) == Vector2{4.0, 6.0}));
    assert(((Vector2{3.0, 4.0} - Vector2{1.0, 2.0}) == Vector2{2.0, 2.0}));
    assert((Vector2{2.0, 4.0} / 2.0 == Vector2{1.0, 2.0}));
    assert((Vector2{1.0, 2.0} != Vector2{2.0, 1.0}));

    Vector2 normalized{3.0, 4.0};
    normalized.normalize();
    assert((normalized == Vector2{0.6, 0.8}));

    Vector2 reset{1.0, 2.0};
    Vector2::set_zero(reset);
    assert(reset == Vector2::zero);
}

void matrix4_tests() {
    const Matrix4 identity = Matrix4::identity();
    assert(identity[0][0] == 1.0);
    assert(identity[1][1] == 1.0);
    assert(identity[2][2] == 1.0);
    assert(identity[3][3] == 1.0);
    assert(identity[0][1] == 0.0);
    assert(identity * identity == identity);

    Matrix4 values;
    values[0][3] = 2.0;
    values[1][3] = 3.0;
    values[2][3] = 4.0;
    assert((identity * values) == values);
    assert((values * identity) == values);

    const Matrix4 translate = Matrix4::translation({2.0, 3.0, 4.0});
    assert(translate[0][3] == 2.0);
    assert(translate[1][3] == 3.0);
    assert(translate[2][3] == 4.0);
    assert(translate[3][3] == 1.0);
    assert((translate.transform_direction({1.0, 2.0, 3.0}) == Vector3{1.0, 2.0, 3.0}));
    assert((translate.transform({1.0, 2.0, 3.0}) == Vector3{3.0, 5.0, 7.0}));
    assert((translate * Vector3{1.0, 2.0, 3.0}) == Vector3{3.0, 5.0, 7.0});

    const Matrix4 scale = Matrix4::scaling({2.0, 3.0, 4.0});
    assert(scale[0][0] == 2.0);
    assert(scale[1][1] == 3.0);
    assert(scale[2][2] == 4.0);
    assert(scale[3][3] == 1.0);
    assert(Matrix4::scaling(2.0)[0][0] == 2.0);
    assert(Matrix4::scaling(2.0)[1][1] == 2.0);
    assert(Matrix4::scaling(2.0)[2][2] == 2.0);

    const double half_pi = std::acos(-1.0) / 2.0;
    const Matrix4 rotate_z = Matrix4::rotation_z(half_pi);
    const Vector3 rotated_direction = rotate_z.transform_direction({1.0, 0.0, 0.0});
    assert(approximately_equal(rotated_direction.x, 0.0));
    assert(approximately_equal(rotated_direction.y, 1.0));
    assert(approximately_equal(rotated_direction.z, 0.0));
    assert(approximately_equal(rotate_z[0][0], 0.0));
    assert(approximately_equal(rotate_z[0][1], -1.0));
    assert(approximately_equal(rotate_z[1][0], 1.0));
    assert(approximately_equal(rotate_z[1][1], 0.0));
    assert(Matrix4::rotation_axis({0.0, 0.0, 1.0}, half_pi) == rotate_z);
    assert(Matrix4::rotation_x(0.0) == identity);
    assert(Matrix4::rotation_y(0.0) == identity);

    bool rejected_zero_axis = false;
    try {
        Matrix4::rotation_axis(Vector3::zero, half_pi);
    } catch (const std::invalid_argument&) {
        rejected_zero_axis = true;
    }
    assert(rejected_zero_axis);
}

void line_tests() {
    const Vector3 a{0.0, 0.0, 0.0};
    const Vector3 b{0.0, 0.0, 10.0};

    bool rejected_degenerate_line = false;
    try {
        const Line3 invalid_line{a, a};
    } catch (const std::invalid_argument&) {
        rejected_degenerate_line = true;
    }
    assert(rejected_degenerate_line);

    const Line3 line{a, b};
    assert(line.calc_point(0.0) == a);
    assert(line.calc_point(1.0) == b);
    assert(approximately_equal(line.dist_point({0.0, 0.0, 5.0}), 0.0));
    assert(approximately_equal(line.dist_point({3.0, 7.0, 5.0}), 7.6157731058639087));
}

void sphere_tests() {
    const Vector3 origin{0.0, 0.0, 0.0};
    const Vector3 end{0.0, 0.0, 10.0};
    const Sphere sphere{origin, 2.0};

    const Line3 line_from_origin{origin, end};
    const Line3 line_from_outside{{0.0, 0.0, -10.0}, end};
    const Line3 line_from_beyond_sphere{end, {0.0, 0.0, 20.0}};
    const Line3 tangent_line{{0.0, 2.0, 10.0}, {0.0, 2.0, 0.0}};
    const Line3 outer_line{{0.0, 2.1, 10.0}, {0.0, 2.1, 0.0}};

    const auto sphere_hits = sphere.intersects(line_from_origin);
    assert(sphere_hits.size() == 2);
    for (const Hit& hit : sphere_hits) {
        assert(hit.normal == sphere.normal(line_from_origin.calc_point(hit.lambda)));
        assert(!hit.barycentric);
    }
    const auto outside_hit = sphere.closest_intersection(line_from_outside);
    assert(outside_hit && approximately_equal(outside_hit->lambda, 0.4));
    assert((outside_hit->normal == Vector3{0.0, 0.0, -1.0}));
    assert(!outside_hit->barycentric);
    const auto origin_hit = sphere.closest_intersection(line_from_origin);
    assert(origin_hit && approximately_equal(origin_hit->lambda, 0.2));
    assert(sphere.intersects(tangent_line).size() == 1);
    assert(sphere.intersects(outer_line).empty());
    assert(!sphere.closest_intersection(line_from_beyond_sphere));
}

void plane_tests() {
    const Plane plane{{0.0, 0.0, 0.0}, {1.0, 1.0, 0.0}};
    const Line3 horizontal_line{{0.0, 1.0, 0.0}, {0.0, 1.0, 10.0}};
    const Line3 tilted_line{{0.0, -1.0, 0.0}, {0.0, 1.0, 10.0}};
    const Line3 in_plane_line{{0.0, 0.0, 0.0}, {-13.5e39, 13.5e39, 83810.16789}};

    assert(plane.intersects(horizontal_line).empty());
    assert(!plane.closest_intersection(horizontal_line));
    const auto plane_hit = plane.closest_intersection(tilted_line);
    assert(plane_hit && approximately_equal(plane_hit->lambda, 0.5));
    assert((plane_hit->point == Vector3{0.0, 0.0, 5.0}));
    assert(plane_hit->normal == plane.n);
    assert(!plane_hit->barycentric);
    assert(!plane.closest_intersection(in_plane_line));
    const auto plane_hits = plane.intersects(tilted_line);
    assert(plane_hits.size() == 1);
    assert((plane_hits.front().point == Vector3{0.0, 0.0, 5.0}));
    assert(plane_hits.front().normal == plane.n);
    assert(!plane_hits.front().barycentric);
    assert(plane.intersects(in_plane_line).empty());

    bool rejected_zero_normal = false;
    try {
        const Plane invalid_plane{{0.0, 0.0, 0.0}, Vector3::zero};
    } catch (const std::invalid_argument&) {
        rejected_zero_normal = true;
    }
    assert(rejected_zero_normal);
}

void triangle_tests() {
    const Vector3 a{0.0, 0.0, 0.0};
    const Vector3 b{0.0, 0.0, 10.0};
    const Vector3 c{0.0, 10.0, 0.0};
    const Triangle3 triangle{a, b, c};

    assert((triangle.barycentric(a) == Vector3{1.0, 0.0, 0.0}));
    assert((triangle.barycentric(b) == Vector3{0.0, 1.0, 0.0}));
    assert((triangle.barycentric(c) == Vector3{0.0, 0.0, 1.0}));
    assert((triangle.barycentric({0.0, 5.0, 5.0}) == Vector3{0.0, 0.5, 0.5}));

    const Line3 ray_inside{{10.0, 5.0, 5.0}, {0.0, 5.0, 5.0}};
    const auto intersections = triangle.intersects(ray_inside);
    assert(intersections.size() == 1);
    assert((intersections.front().point == Vector3{0.0, 5.0, 5.0}));
    assert(intersections.front().normal == triangle.normal(Vector3{0.0, 5.0, 5.0}));
    assert((intersections.front().barycentric == Vector3{0.0, 0.5, 0.5}));
    const auto triangle_hit = triangle.closest_intersection(ray_inside);
    assert(triangle_hit && approximately_equal(triangle_hit->lambda, 1.0));
    assert((triangle_hit->point == Vector3{0.0, 5.0, 5.0}));
    assert((triangle_hit->barycentric == Vector3{0.0, 0.5, 0.5}));

    const Vector3 outside_barycentric = triangle.barycentric({0.0, 8.0, 1.0});
    assert(approximately_equal(outside_barycentric.x, 0.1));
    assert(approximately_equal(outside_barycentric.y, 0.1));
    assert(approximately_equal(outside_barycentric.z, 0.8));

    const Line3 ray_outside{{10.0, 15.0, 15.0}, {0.0, 15.0, 15.0}};
    assert(triangle.intersects(ray_outside).empty());
    assert(!triangle.closest_intersection(ray_outside));

    bool rejected_degenerate_triangle = false;
    try {
        const Triangle3 invalid_triangle{a, b, b};
    } catch (const std::invalid_argument&) {
        rejected_degenerate_triangle = true;
    }
    assert(rejected_degenerate_triangle);
}
}

int main() {
    vector2_tests();
    matrix4_tests();
    line_tests();
    sphere_tests();
    plane_tests();
    triangle_tests();
    std::cout << "All geom3 tests passed.\n";
}
