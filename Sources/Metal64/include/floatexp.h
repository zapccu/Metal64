//
//  floatexp.h
//  Metal64
//
//  Created by Dirk Braner on 10.12.26.
//

#ifndef __floatexp_H
#define __floatexp_H

#include "f64.h"

#pragma once
#include "f64pragma.h"

using namespace metal;


struct floatexp {
    float mantissa; // Normalized to range [0.5, 1.0) or (-1.0, -0.5] for negative values, or 0.0f for zero
    int exp;        // Base 2 exponent: value = mantissa * 2^exp

    // Default constructor (zero)
    floatexp() : mantissa(0.0f), exp(0) {}

    // Construct floatexp from float
    floatexp(float value) {
        if (!isfinite(value) || value == 0.0f) {
            mantissa = 0.0f;
            exp = 0;
        } else {
            int e = 0;
            float m = frexp(value, &e); // m in [0.5, 1.0), value == m * 2^e
            mantissa = m;
            exp = e;
        }
    }

    // Construct floatexp from mantissa and exponent
    floatexp(float m, int e) : mantissa(m), exp(e) {
        normalize();
    }

    // Normalize mantissa to [0.5, 1.0) or (-1.0, -0.5] for negative values
    void normalize() {
        if (!isfinite(mantissa) || mantissa == 0.0f) {
            mantissa = 0.0f;
            exp = 0;
            return;
        }
        int delta = 0;
        mantissa = frexp(mantissa, &delta);
        exp += delta;
    }

    // Convert floatexp to float
    float toFloat() const {
        if (mantissa == 0.0f) {
            return 0.0f;
        }
        return ldexp(mantissa, exp);
    }

    // Unary minus
    floatexp operator - () const {
        return floatexp(-mantissa, exp);
    }

};

// Convert floatexp to float
static inline float flt(floatexp a) {
    return a.toFloat();
}

// Convert floatexp to f64
static inline f64 flt64(floatexp a) {
    return f64(a.toFloat());
}

// Multiplication: (m1 * 2^e1) * (m2 * 2^e2) = (m1 * m2) * 2^(e1 + e2)
static inline floatexp operator * (floatexp lhs, floatexp rhs) {
    return (lhs.mantissa == 0.0f || rhs.mantissa == 0.0f)
        ? floatexp(0.0f, 0)
        : floatexp(lhs.mantissa * rhs.mantissa, lhs.exp + rhs.exp);
}

// Division: (m1 * 2^e1) / (m2 * 2^e2) = (m1 / m2) * 2^(e1 - e2)
static inline floatexp operator / (floatexp lhs, floatexp rhs) {
    if (lhs.mantissa == 0.0f) {
        return floatexp(0.0f, 0);
    }
    if (rhs.mantissa == 0.0f) {
        // Safe fallback in Metal (no hardware trap)
        float sign = (lhs.mantissa < 0.0f) ? -1.0f : 1.0f;
        return floatexp(sign * INFINITY, 0);
    }
    return floatexp(lhs.mantissa / rhs.mantissa, lhs.exp - rhs.exp);
}

// Addition: Align exponents, add mantissas, normalize
static floatexp operator + (floatexp lhs, floatexp rhs) {
    if (lhs.mantissa == 0.0f) return rhs;
    if (rhs.mantissa == 0.0f) return lhs;

    int diff = lhs.exp - rhs.exp;

    // Ignore lhs or rhs if the exponent difference is too large (beyond/below 24 bits)
    if (diff > 24) {
        return lhs;
    }
    if (diff < -24) {
        return rhs;
    }

    if (diff >= 0) {
        float aligned_rhs = ldexp(rhs.mantissa, -diff);
        return floatexp(lhs.mantissa + aligned_rhs, lhs.exp);
    } else {
        float aligned_lhs = ldexp(lhs.mantissa, diff);
        return floatexp(aligned_lhs + rhs.mantissa, rhs.exp);
    }
}

// Subtraction: a - b == a + (-b)
static inline floatexp operator - (floatexp lhs, floatexp rhs) {
    return lhs + (-rhs);
}

// Equal
static bool operator == (floatexp lhs, floatexp rhs) {
    if (lhs.mantissa == 0.0f && rhs.mantissa == 0.0f) {
        return true;
    }
    if (isinf(lhs.mantissa) || isinf(rhs.mantissa)) {
        return lhs.mantissa == rhs.mantissa;
    }
    return (lhs.exp == rhs.exp) && (lhs.mantissa == rhs.mantissa);
}

// Less than
static bool operator < (floatexp lhs, floatexp rhs) {
    if (lhs == rhs) return false;
    if (isinf(lhs.mantissa) || isinf(rhs.mantissa)) {
        return lhs.toFloat() < rhs.toFloat();
    }
    if (lhs.mantissa == 0.0f) return rhs.mantissa > 0.0f;
    if (rhs.mantissa == 0.0f) return lhs.mantissa < 0.0f;

    bool neg_a = lhs.mantissa < 0.0f;
    bool neg_b = rhs.mantissa < 0.0f;

    if (neg_a != neg_b) {
        return neg_a;
    }

    // Both positive
    if (!neg_a) {
        if (lhs.exp != rhs.exp) return lhs.exp < rhs.exp;
        return lhs.mantissa < rhs.mantissa;
    }

    // Both negative
    if (lhs.exp != rhs.exp) return lhs.exp > rhs.exp;
    return lhs.mantissa < rhs.mantissa;
}

// Greater than
static inline bool operator > (floatexp lhs, floatexp rhs) {
    return rhs < lhs;
}

static floatexp sqrt(floatexp x) {
    if (!isfinite(x.mantissa) || x.mantissa == 0.0f) {
        return floatexp(0.0f, 0);
    }
    if (x.mantissa < 0.0f) {
        // Kein reelles Ergebnis: je nach Wunsch 0.0f oder NAN
        return floatexp(NAN, 0);
    }

    x.normalize();

    int e = x.exp;
    float m = x.mantissa;

    // Arithmetisches Rechtsshift bzw. Floor-Division durch 2 für beliebige int-Werte
    int half_exp;
    if ((e & 1) != 0) {
        // e ist ungerade: m * 2^e = (2*m) * 2^(e - 1)
        m *= 2.0f;
        half_exp = (e - 1) >> 1;
    } else {
        // e ist gerade: m * 2^e = m * 2^(2 * (e/2))
        half_exp = e >> 1;
    }

    float r = sqrt(m);
    return floatexp(r, half_exp);
}

#endif
