//
//  f64exp.h
//  Metal64
//
//  Created by Dirk Braner on 09.12.26.
//

#ifndef __F64EXP_H
#define __F64EXP_H

#include "f64.h"

#pragma once
#include "f64pragma.h"

using namespace metal;


struct f64exp {
    f64 m;   // Normiert auf ca. [0.5, 1.0) bzw. (-1.0, -0.5], oder 0 bei Null
    int exp; // Basis-2-Exponent: Wert entspricht m * 2^exp

    f64exp() : m(f64(0.0f)), exp(0) {}

    f64exp(float value) : m(f64(0.0f)), exp(0) {
        if (!isfinite(value) || value == 0.0f) {
            m = f64(0.0f);
            exp = 0;
        } else {
            int e = 0;
            float norm_f = frexp(value, e);
            m = f64(norm_f);
            exp = e;
        }
    }

    f64exp(f64 mantissa, int exponent) : m(mantissa), exp(exponent) {
        normalize();
    }

    // Normiert m so, dass |m.v.x| in [0.5, 1.0) liegt (falls nicht null)
    void normalize() {
        if (!isfinite(m.v.x) || m.v.x == 0.0f) {
            m = f64(0.0f);
            exp = 0;
            return;
        }

        int delta = 0;
        float hi_norm = frexp(m.v.x, delta);

        if (delta != 0) {
            // Beide Anteile (hi und lo) um denselben Exponenten-Delta skalieren
            m.v = ldexp(m.v, -delta);
            m.v.x = hi_norm;
            exp += delta;
        }
    }

    // Rückwandlung in f64 (bei extremem exp ggf. Unterlauf zu 0 oder Überlauf zu inf)
    f64 tof64() const {
        if (m.v.x == 0.0f) {
            return f64(0.0f);
        }
        f64 res;
        res.v = ldexp(m.v, exp);
        return res;
    }

    // Unary minus
    f64exp operator - () const {
        return f64exp(-m, exp);
    }

};


// Multiplikation: (m1 * 2^e1) * (m2 * 2^e2) = (m1 * m2) * 2^(e1 + e2)
static inline f64exp operator * (f64exp lhs, f64exp rhs) {
    if (lhs.m.v.x == 0.0f || rhs.m.v.x == 0.0f) {
        return f64exp(f64(0.0f), 0);
    }
    return f64exp(lhs.m * rhs.m, lhs.exp + rhs.exp);
}

// Division: (m1 * 2^e1) / (m2 * 2^e2) = (m1 / m2) * 2^(e1 - e2)
static inline f64exp operator / (f64exp lhs, f64exp rhs) {
    if (lhs.m.v.x == 0.0f) {
        return f64exp(f64(0.0f), 0);
    }
    if (rhs.m.v.x == 0.0f) {
        float sign = (lhs.m.v.x < 0.0f) ? -1.0f : 1.0f;
        return f64exp(f64(sign * INFINITY), 0);
    }
    return f64exp(lhs.m / rhs.m, lhs.exp - rhs.exp);
}

// Addition: Exponenten ausrichten, f64-Mantissen addieren, normieren
static f64exp operator + (f64exp lhs, f64exp rhs) {
    if (lhs.m.v.x == 0.0f) return rhs;
    if (rhs.m.v.x == 0.0f) return lhs;

    int diff = lhs.exp - rhs.exp;

    // f64 hat ca. 106 Bit Präzision; bei mehr als ~106 Bit Exponentenunterschied
    // geht der kleinere Summand in der Mantisse vollständig unter.
    if (diff > 106) {
        return lhs;
    }
    if (diff < -106) {
        return rhs;
    }

    if (diff >= 0) {
        f64 aligned_rhs;
        aligned_rhs.v = ldexp(rhs.m.v, -diff);
        return f64exp(lhs.m + aligned_rhs, lhs.exp);
    } else {
        f64 aligned_lhs;
        aligned_lhs.v = ldexp(lhs.m.v, diff);
        return f64exp(aligned_lhs + rhs.m, rhs.exp);
    }
}

// Subtraktion: a - b == a + (-b)
static inline f64exp operator - (f64exp lhs, f64exp rhs) {
    return lhs + (-rhs);
}

// Compare
static bool operator == (f64exp lhs, f64exp rhs) {
    if (lhs.m.v.x == 0.0f && rhs.m.v.x == 0.0f) {
        return true;
    }
    if (isinf(lhs.m.v.x) || isinf(rhs.m.v.x)) {
        return lhs.m.v.x == rhs.m.v.x;
    }
    return (lhs.exp == rhs.exp) && (lhs.m == rhs.m);
}

static bool operator < (f64exp lhs, f64exp rhs) {
    if (lhs == rhs) return false;
    if (isinf(lhs.m.v.x) || isinf(rhs.m.v.x)) {
        return lhs.tof64().v.x < rhs.tof64().v.x;
    }
    if (lhs.m.v.x == 0.0f) return rhs.m.v.x > 0.0f;
    if (rhs.m.v.x == 0.0f) return lhs.m.v.x < 0.0f;

    bool neg_a = lhs.m.v.x < 0.0f;
    bool neg_b = rhs.m.v.x < 0.0f;

    if (neg_a != neg_b) {
        return neg_a;
    }

    if (!neg_a) {
        if (lhs.exp != rhs.exp) return lhs.exp < rhs.exp;
        return lhs.m < rhs.m;
    }

    // Beide negativ: größerer Exponent bedeutet größeren Betrag -> kleinerer Wert
    if (lhs.exp != rhs.exp) return lhs.exp > rhs.exp;
    return lhs.m < rhs.m;
}

static inline bool operator > (f64exp lhs, f64exp rhs) {
    return rhs < lhs;
}

// Convert f64exp to f64
static inline f64 flt64(f64exp x) {
    return x.tof64();
}

static inline f64 f64SqrtNormalized(f64 s) {
    // Startwert aus float-Schätzung (~24 Bit)
    f64 y = f64(sqrt(s.v.x));
    if (y.v.x == 0.0f) {
        return f64(0.0f);
    }

    // Zwei Newton-Raphson-Schritte reichen für ~106 Bit (Double-Double)
    // y = 0.5 * (y + s / y)
    y = f64(0.5f) * (y + (s / y));
    y = f64(0.5f) * (y + (s / y));
    return y;
}

static f64exp sqrt(f64exp x) {
    if (!isfinite(x.m.v.x) || x.m.v.x == 0.0f) {
        return f64exp(f64(0.0f), 0);
    }
    if (x.m.v.x < 0.0f) {
        return f64exp(f64(NAN), 0);
    }

    x.normalize();

    int e = x.exp;
    f64 m = x.m;
    int half_exp;

    if ((e & 1) != 0) {
        // Ungerader Exponent: m * 2^e = (2 * m) * 2^(e - 1)
        f64 two_m;
        two_m.v = ldexp(m.v, 1);
        m = two_m;
        half_exp = (e - 1) >> 1;
    } else {
        // Gerader Exponent
        half_exp = e >> 1;
    }

    f64 root_m = f64SqrtNormalized(m);
    return f64exp(root_m, half_exp);
}


#endif
