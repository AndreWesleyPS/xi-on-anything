#include "layout.h"

/* The big tile's share of the width. */
#define BIG_SHARE 0.75f
/* What the grid's tiles are shaped like, to choose rows and columns. */
#define ASPECT (16.0f / 9.0f)

static struct rect inset(float x, float y, float w, float h, float gap)
{
	struct rect r = { x + gap, y + gap, w - 2 * gap, h - 2 * gap };

	if (r.w < 1)
		r.w = 1;
	if (r.h < 1)
		r.h = 1;
	return r;
}

/* The columns that make the pictures largest, the most of them if equal. */
static int columns(int n, float width, float height)
{
	int best = 1;
	float most = 0;

	for (int c = 1; c <= n; ++c) {
		int rows = (n + c - 1) / c;
		float w = width / (float)c, h = height / (float)rows;
		float fit = w < h * ASPECT ? w : h * ASPECT;

		if (fit >= most)
			most = fit, best = c;
	}
	return best;
}

void layout_tiles(enum layout l, int n, int big, float width, float height,
		  float gap, struct rect *out)
{
	if (n <= 0)
		return;
	if (l == LAYOUT_BIG && n > 1 && big >= 0 && big < n) {
		float side = width * BIG_SHARE;
		float each = height / (float)(n - 1);
		int row = 0;

		for (int i = 0; i < n; ++i)
			out[i] = i == big ? inset(0, 0, side, height, gap) :
					    inset(side, each * (float)row++,
						  width - side, each, gap);
		return;
	}
	int c = columns(n, width, height), rows = (n + c - 1) / c;

	for (int i = 0; i < n; ++i)
		out[i] = inset(width / (float)c * (float)(i % c),
			       height / (float)rows * (float)(i / c),
			       width / (float)c, height / (float)rows, gap);
}

struct rect layout_fit(struct rect r, float w, float h)
{
	struct rect o = r;

	if (w <= 0 || h <= 0)
		return r;
	if (r.w * h > r.h * w)
		o.w = r.h * w / h;
	else
		o.h = r.w * h / w;
	o.x += (r.w - o.w) / 2;
	o.y += (r.h - o.h) / 2;
	return o;
}

int layout_next(const int *usable, int n, int at, int step)
{
	/* from none, the first step lands on the first or the last */
	int from = at < 0 ? (step > 0 ? -1 : n) : at;

	for (int k = 1; k <= n; ++k) {
		int i = ((from + step * k) % n + n) % n;

		if (usable[i])
			return i;
	}
	return at;
}

int rect_has(struct rect r, float x, float y)
{
	return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}
