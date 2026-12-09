//
//  f64exp.h
//  Metal64
//
//  Created by Dirk Braner on 09.12.26.
//

#ifndef __F64EXP_H
#define __F64EXP_H

#include <metal_stdlib>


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
            float norm_f = frexp(value, &e);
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
        float hi_norm = frexp(m.v.x, &delta);

        if (delta != 0) {
            // Beide Anteile (hi und lo) um denselben Exponenten-Delta skalieren
            m.v = ldexp(m.v, -delta);
            m.v.x = hi_norm;
            exp += delta;
        }
    }

    // Rückwandlung in f64 (bei extremem exp ggf. Unterlauf zu 0 oder Überlauf zu inf)
    f64 to_f64() const {
        if (m.v.x == 0.0f) {
            return f64(0.0f);
        }
        f64 res;
        res.v = ldexp(m.v, exp);
        return res;
    }

    // Unäres Minus
    f64exp operator-() const {
        return f64exp(-m, exp);
    }

    // Multiplikation: (m1 * 2^e1) * (m2 * 2^e2) = (m1 * m2) * 2^(e1 + e2)
    f64exp operator * (const f64exp& rhs) const {
        if (m.v.x == 0.0f || rhs.m.v.x == 0.0f) {
            return f64exp(f64(0.0f), 0);
        }
        return f64exp(m * rhs.m, exp + rhs.exp);
    }

    // Division: (m1 * 2^e1) / (m2 * 2^e2) = (m1 / m2) * 2^(e1 - e2)
    f64exp operator / (const f64exp& rhs) const {
        if (m.v.x == 0.0f) {
            return f64exp(f64(0.0f), 0);
        }
        if (rhs.m.v.x == 0.0f) {
            float sign = (m.v.x < 0.0f) ? -1.0f : 1.0f;
            return f64exp(f64(sign * INFINITY), 0);
        }
        return f64exp(m / rhs.m, exp - rhs.exp);
    }

    // Addition: Exponenten ausrichten, f64-Mantissen addieren, normieren
    f64exp operator + (const f64exp& rhs) const {
        if (m.v.x == 0.0f) return rhs;
        if (rhs.m.v.x == 0.0f) return *this;

        int diff = exp - rhs.exp;

        // f64 hat ca. 106 Bit Präzision; bei mehr als ~106 Bit Exponentenunterschied
        // geht der kleinere Summand in der Mantisse vollständig unter.
        if (diff > 106) {
            return *this;
        }
        if (diff < -106) {
            return rhs;
        }

        if (diff >= 0) {
            f64 aligned_rhs;
            aligned_rhs.v = ldexp(rhs.m.v, -diff);
            return f64exp(m + aligned_rhs, exp);
        } else {
            f64 aligned_lhs;
            aligned_lhs.v = ldexp(m.v, diff);
            return f64exp(aligned_lhs + rhs.m, rhs.exp);
        }
    }

    // Subtraktion: a - b == a + (-b)
    f64exp operator - (const f64exp& rhs) const {
        return *this + (-rhs);
    }

    // Vergleiche
    bool operator == (const f64exp& rhs) const {
        if (m.v.x == 0.0f && rhs.m.v.x == 0.0f) {
            return true;
        }
        if (isinf(m.v.x) || isinf(rhs.m.v.x)) {
            return m.v.x == rhs.m.v.x;
        }
        return (exp == rhs.exp) && (m == rhs.m);
    }

    bool operator < (const f64exp& rhs) const {
        if (*this == rhs) return false;
        if (isinf(m.v.x) || isinf(rhs.m.v.x)) {
            return to_f64().v.x < rhs.to_f64().v.x;
        }
        if (m.v.x == 0.0f) return rhs.m.v.x > 0.0f;
        if (rhs.m.v.x == 0.0f) return m.v.x < 0.0f;

        bool neg_a = m.v.x < 0.0f;
        bool neg_b = rhs.m.v.x < 0.0f;

        if (neg_a != neg_b) {
            return neg_a;
        }

        if (!neg_a) {
            if (exp != rhs.exp) return exp < rhs.exp;
            return m < rhs.m;
        }

        // Beide negativ: größerer Exponent bedeutet größeren Betrag -> kleinerer Wert
        if (exp != rhs.exp) return exp > rhs.exp;
        return m < rhs.m;
    }

    bool operator > (const f64exp& rhs) const {
        return rhs < *this;
    }
};

#endif
