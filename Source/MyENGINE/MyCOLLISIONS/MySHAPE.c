#include "MySHAPE.h"

/* --- Helper interni ---
 * Le posizioni sono int16_t ma tutti i calcoli intermedi sono in int32_t
 * (o uint64_t per i confronti con i quadrati) per evitare overflow. */

static inline uint32_t abs_diff_i32(int32_t a, int32_t b) {
    return (uint32_t)((a > b) ? (a - b) : (b - a));
}

static inline int32_t clamp_i32(int32_t val, int32_t min, int32_t max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

static inline int32_t min_i32(int32_t a, int32_t b) {
    return (a < b) ? a : b;
}

static inline int32_t max_i32(int32_t a, int32_t b) {
    return (a > b) ? a : b;
}

/* dx^2 + dy^2 <= r^2 senza overflow: r <= UINT16_MAX, quindi r^2 entra in uint32_t */
static inline bool dist2_le_radius2(uint32_t dx, uint32_t dy, uint32_t r) {
    if (dx > r || dy > r) return false;
    uint32_t r2 = r * r;
    uint32_t dx2 = dx * dx;
    return dx2 <= r2 && (dy * dy) <= (r2 - dx2);
}

/* --- Intersection --- */

bool MySHAPE_is_rect_empty(MySHAPE_rect_t rect) {
    return (rect.size.x == 0) || (rect.size.y == 0);
}

MySHAPE_rect_t MySHAPE_intersect_rect_rect(MySHAPE_rect_t rect1, MySHAPE_rect_t rect2) {
    int32_t x1 = max_i32(rect1.pos.x, rect2.pos.x);
    int32_t y1 = max_i32(rect1.pos.y, rect2.pos.y);

    int32_t x2 = min_i32((int32_t)rect1.pos.x + rect1.size.x, (int32_t)rect2.pos.x + rect2.size.x);
    int32_t y2 = min_i32((int32_t)rect1.pos.y + rect1.size.y, (int32_t)rect2.pos.y + rect2.size.y);

    if (x1 >= x2 || y1 >= y2) {
        return (MySHAPE_rect_t){ {0, 0}, {0, 0} };
    }

    return (MySHAPE_rect_t){
        .pos  = { (int16_t)x1, (int16_t)y1 },
        .size = { (uint16_t)(x2 - x1), (uint16_t)(y2 - y1) }
    };
}

/* --- Rect --- */

bool MySHAPE_is_colliding_rect_rect(MySHAPE_rect_t rect1, MySHAPE_rect_t rect2) {
    int32_t r1_x1 = rect1.pos.x;
    int32_t r1_y1 = rect1.pos.y;
    int32_t r1_x2 = r1_x1 + rect1.size.x;
    int32_t r1_y2 = r1_y1 + rect1.size.y;

    int32_t r2_x1 = rect2.pos.x;
    int32_t r2_y1 = rect2.pos.y;
    int32_t r2_x2 = r2_x1 + rect2.size.x;
    int32_t r2_y2 = r2_y1 + rect2.size.y;
	/* touch with no intersection also counts as collision...
    return (r1_x1 <= r2_x2) && (r1_x2 >= r2_x1) &&
           (r1_y1 <= r2_y2) && (r1_y2 >= r2_y1);
	*/
	return (r1_x1 < r2_x2) && (r1_x2 > r2_x1) &&
           (r1_y1 < r2_y2) && (r1_y2 > r2_y1);
	
}

bool MySHAPE_is_colliding_rect_point(MySHAPE_rect_t rect, vec2_int16_t point) {
    int32_t x1 = rect.pos.x;
    int32_t y1 = rect.pos.y;
    int32_t x2 = x1 + rect.size.x;
    int32_t y2 = y1 + rect.size.y;

    return (point.x >= x1) && (point.x <= x2) &&
           (point.y >= y1) && (point.y <= y2);
}

bool MySHAPE_is_colliding_rect_circle(MySHAPE_rect_t rect, MySHAPE_circle_t circle) {
    int32_t closest_x = clamp_i32(circle.pos.x, rect.pos.x, (int32_t)rect.pos.x + rect.size.x);
    int32_t closest_y = clamp_i32(circle.pos.y, rect.pos.y, (int32_t)rect.pos.y + rect.size.y);

    uint32_t dx = abs_diff_i32(circle.pos.x, closest_x);
    uint32_t dy = abs_diff_i32(circle.pos.y, closest_y);

    return dist2_le_radius2(dx, dy, circle.radius);
}

bool MySHAPE_is_colliding_rect_diamond(MySHAPE_rect_t rect, MySHAPE_diamond_t diamond) {
    /* Il punto del rettangolo che minimizza la distanza di Manhattan dal centro
       è esattamente il punto clampato su X e Y */
    int32_t closest_x = clamp_i32(diamond.pos.x, rect.pos.x, (int32_t)rect.pos.x + rect.size.x);
    int32_t closest_y = clamp_i32(diamond.pos.y, rect.pos.y, (int32_t)rect.pos.y + rect.size.y);

    uint32_t dx = abs_diff_i32(diamond.pos.x, closest_x);
    uint32_t dy = abs_diff_i32(diamond.pos.y, closest_y);

    return (dx + dy) <= (uint32_t)diamond.radius;
}

/* --- Point --- */

bool MySHAPE_is_colliding_point_point(vec2_int16_t point1, vec2_int16_t point2) {
    return (point1.x == point2.x) && (point1.y == point2.y);
}

bool MySHAPE_is_colliding_point_circle(vec2_int16_t point, MySHAPE_circle_t circle) {
    uint32_t dx = abs_diff_i32(point.x, circle.pos.x);
    uint32_t dy = abs_diff_i32(point.y, circle.pos.y);

    return dist2_le_radius2(dx, dy, circle.radius);
}

bool MySHAPE_is_colliding_point_diamond(vec2_int16_t point, MySHAPE_diamond_t diamond) {
    uint32_t dx = abs_diff_i32(point.x, diamond.pos.x);
    uint32_t dy = abs_diff_i32(point.y, diamond.pos.y);

    return (dx + dy) <= (uint32_t)diamond.radius;
}

/* --- Circle --- */

bool MySHAPE_is_colliding_circle_circle(MySHAPE_circle_t circle1, MySHAPE_circle_t circle2) {
    uint32_t dx    = abs_diff_i32(circle1.pos.x, circle2.pos.x);
    uint32_t dy    = abs_diff_i32(circle1.pos.y, circle2.pos.y);
    uint32_t r_sum = (uint32_t)circle1.radius + circle2.radius;

    if (dx > r_sum || dy > r_sum) return false;

    uint64_t dx2 = (uint64_t)dx * dx;
    uint64_t dy2 = (uint64_t)dy * dy;
    uint64_t r2  = (uint64_t)r_sum * r_sum;

    return (dx2 + dy2) <= r2;
}

bool MySHAPE_is_colliding_circle_diamond(MySHAPE_circle_t circle, MySHAPE_diamond_t diamond) {
    /* Sfrutta la simmetria nei 4 quadranti */
    uint32_t dx = abs_diff_i32(circle.pos.x, diamond.pos.x);
    uint32_t dy = abs_diff_i32(circle.pos.y, diamond.pos.y);
    uint32_t rd = diamond.radius;
    uint32_t rc = circle.radius;
    uint64_t rc2 = (uint64_t)rc * rc;

    /* 1. Il centro del cerchio è già dentro il rombo */
    if (dx + dy <= rd) {
        return true;
    }

    /* 2. Il punto più vicino è il vertice superiore/inferiore (0, rd) */
    if (dy >= dx + rd) {
        uint32_t dist_y = dy - rd;
        return ((uint64_t)dx * dx + (uint64_t)dist_y * dist_y) <= rc2;
    }

    /* 3. Il punto più vicino è il vertice destro/sinistro (rd, 0) */
    if (dx >= dy + rd) {
        uint32_t dist_x = dx - rd;
        return ((uint64_t)dist_x * dist_x + (uint64_t)dy * dy) <= rc2;
    }

    /* 4. Il punto più vicino cade sul lato obliquo x + y = rd:
          distanza = (dx + dy - rd) / sqrt(2) <= rc  ==>  (dx + dy - rd)^2 <= 2 * rc^2 */
    uint32_t num = dx + dy - rd;
    return ((uint64_t)num * num) <= (2ULL * rc2);
}

/* --- Diamond --- */

bool MySHAPE_is_colliding_diamond_diamond(MySHAPE_diamond_t diamond1, MySHAPE_diamond_t diamond2) {
    uint32_t dx    = abs_diff_i32(diamond1.pos.x, diamond2.pos.x);
    uint32_t dy    = abs_diff_i32(diamond1.pos.y, diamond2.pos.y);
    uint32_t r_sum = (uint32_t)diamond1.radius + diamond2.radius;

    return (dx + dy) <= r_sum;
}
