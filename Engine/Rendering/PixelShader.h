#pragma once

#include <cstdint>

#include "Fragment.h"
#include "VaryingSpan.h"

class PixelShader
{
public:
    virtual ~PixelShader() = default;

    virtual float GetOpacity() const { return 1.0f; }

    // Computes the color of a fragment; must not modify the shader.
    virtual uint32_t Shade(const Fragment& fragment) const = 0;

    // Default span shading that calls Shade for each pixel; must not modify the shader.
    virtual void ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const;

protected:
    // Walks the span and calls the given function for each fragment.
    template <typename ShadeFunction>
    static void ForEachFragment(const VaryingSpan& span, uint32_t* pixels, ShadeFunction shade)
    {
        if (span.perspective)
            ForEachFragment<true>(span, pixels, shade);
        else
            ForEachFragment<false>(span, pixels, shade);
    }

private:
    // Loop specialized with or without perspective correction.
    template <bool PERSPECTIVE, typename ShadeFunction>
    static void ForEachFragment(
        const VaryingSpan& span,
        uint32_t* pixels,
        ShadeFunction shade)
    {
        Varyings varyings = span.start;
        float invW = span.invWStart;

        Fragment fragment;
        fragment.y = span.y;

        for (int i = 0; i < span.count; ++i)
        {
            fragment.x = span.minX + i;

            if constexpr (PERSPECTIVE)
            {
				//UV numerator = varyings.uv * invW
                const glm::vec2 uvNumerator = varyings.uv;
                const float q = invW;

                if (q > 1e-8f)
                {
                    const float invQ = 1.0f / q;
                    const float invQSquared = invQ * invQ;

					//Corrected varyings = varyings * invW
                    fragment.varyings = varyings * invQ;

					//Derivatives of UV with respect to screen space coordinates, corrected for perspective
                    fragment.dudx =
                        (span.uvDx.x * q -
                            uvNumerator.x * span.invWDx)
                        * invQSquared;

                    fragment.dvdx =
                        (span.uvDx.y * q -
                            uvNumerator.y * span.invWDx)
                        * invQSquared;

                    fragment.dudy =
                        (span.uvDy.x * q -
                            uvNumerator.x * span.invWDy)
                        * invQSquared;

                    fragment.dvdy =
                        (span.uvDy.y * q -
                            uvNumerator.y * span.invWDy)
                        * invQSquared;
                }
                else
                {
                    fragment.varyings = varyings;
                    fragment.dudx = fragment.dvdx = 0.0f;
                    fragment.dudy = fragment.dvdy = 0.0f;
                }

                invW += span.invWStep;
            }
            else
            {
                fragment.varyings = varyings;

				//In the case of no perspective correction, the derivatives are simply the values from the span.
                fragment.dudx = span.uvDx.x;
                fragment.dvdx = span.uvDx.y;
                fragment.dudy = span.uvDy.x;
                fragment.dvdy = span.uvDy.y;
            }

            pixels[i] = shade(fragment);
            varyings = varyings + span.step;
        }
    }
};