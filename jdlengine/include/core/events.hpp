#pragma once

#include "size.hpp"


namespace jdl
{
namespace core
{

/**
 * @brief Identifies the concrete type of an Event.
 */
enum class EventType
{
	eResize
};

/**
 * @brief Base class of all the events emitted by the window.
 *
 * Handlers check type() then static_cast the event to its concrete type.
 */
class Event
{
public:
	virtual ~Event() = default;

	/**
	 * @brief Returns the event type.
	 */
	EventType type() const { return m_type; }

protected:
	/**
	 * @brief Creates an event.
	 * @param type The concrete event type.
	 */
	explicit Event(EventType type) : m_type(type) {}

private:
	EventType m_type;
};


/**
 * @brief Emitted when the window framebuffer is resized.
 */
class ResizeEvent : public Event
{
public:
	/**
	 * @brief Creates a resize event.
	 * @param size The new framebuffer size, in pixels.
	 */
	explicit ResizeEvent(Size size) : Event(EventType::eResize), m_size(size) {}

	/**
	 * @brief Returns the new framebuffer size, in pixels.
	 */
	Size size() const { return m_size; }

private:
	Size m_size;
};

} // namespace core
} // namespace jdl
