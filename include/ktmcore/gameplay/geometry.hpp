#pragma once
#include <ktmcore/gameplay/coordinates.hpp>

namespace ktmcore::gameplay::geometry {

struct Line { float a, b, c; };
int octant(double degrees);
int sector(double degrees);
Position axis(int direction, int steps = 8);
std::vector<int> turn_steps(int start, int finish);
Position unit(Position vector);
Position offset(Position point, Position vector, double distance);
Position move(Position point, int direction, double distance);
Position from_end(Position start, Position finish, double distance);
Position rotate(Position vector, double degrees);
double bearing(Position vector);
double angle_from(Position start, Position finish);
double sweep(Position start, Position finish, Position center = {});
bool in_circle(Position point, Position center, double radius);
bool in_half(Position point, Position center, Position forward, double radius);
bool negative(Position point, Position a, Position b);
bool in_triangle(Position point, Position a, Position b, Position c);
bool in_quad(Position point, Position a, Position b, Position c, Position d);
bool on_segment(Position point, Position a, Position b);
int side(Position point, Position a, Position b);
Line normal_line(Position point, Position normal);
Line line(Position point, Position direction);
bool on_line(Position point, Line coeff);
Position projection(Position point, Line coeff);
double distance_to_line(Position point, Line coeff);
std::array<Position,2> line_pair(Position point, Line coeff, double distance);
Point subtract_points(Point a, Point b);
std::string size_text(Point size);
std::string value_text(float number);
std::string line_text(Line coeff);

} // namespace ktmcore::gameplay::geometry
