#include "BoundingBox.h"

#include <limits>

// Returns a box that contains nothing yet, ready to grow with Expand.
BoundingBox BoundingBox::Empty()
{
	const float largest = std::numeric_limits<float>::max();
	return { glm::vec3(largest), glm::vec3(-largest) };
}

// Grows the box just enough to contain the point.
void BoundingBox::Expand(const glm::vec3& point)
{
	m_min = glm::min(m_min, point);
	m_max = glm::max(m_max, point);
}

// Returns the center of the box.
glm::vec3 BoundingBox::GetCenter() const
{
	return (m_min + m_max) * 0.5f;
}

// Returns the radius of the sphere enclosing the box.
float BoundingBox::GetRadius() const
{
	return glm::length(m_max - GetCenter());
}