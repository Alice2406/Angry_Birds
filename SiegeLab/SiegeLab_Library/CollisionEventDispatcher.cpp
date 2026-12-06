#include "CollisionEventDispatcher.h"
#include <algorithm>
namespace siegelablib
{
CollisionEventDispatcher::SubscriptionToken
CollisionEventDispatcher::Subscribe(ICollisionListener& _listener)
{
  const SubscriptionToken token = m_next_token++;
  m_entries.push_back({token, &_listener});
  return token;
}
void CollisionEventDispatcher::Unsubscribe(SubscriptionToken _token)
{
  for (Entry& entry : m_entries)
    if (entry.token == _token) entry.listener = nullptr;
  if (!m_dispatching)
    m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(),
        [](const Entry& _entry) { return _entry.listener == nullptr; }),
        m_entries.end());
}
void CollisionEventDispatcher::Publish(
    const std::vector<CollisionEvent>& _events)
{
  m_dispatching = true;
  for (const CollisionEvent& event : _events)
    for (const Entry& entry : m_entries)
      if (entry.listener != nullptr) entry.listener->OnCollision(event);
  m_dispatching = false;
  m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(),
      [](const Entry& _entry) { return _entry.listener == nullptr; }),
      m_entries.end());
}
}
