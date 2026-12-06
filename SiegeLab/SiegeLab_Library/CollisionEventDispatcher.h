#ifndef SIEGELAB_LIBRARY_COLLISION_EVENT_DISPATCHER_H_
#define SIEGELAB_LIBRARY_COLLISION_EVENT_DISPATCHER_H_
#include <vector>
#include "AudioTypes.h"
namespace siegelablib
{
class CollisionEventDispatcher
{
 public:
  using SubscriptionToken = unsigned long;
  SubscriptionToken Subscribe(ICollisionListener& _listener);
  void Unsubscribe(SubscriptionToken _token);
  void Publish(const std::vector<CollisionEvent>& _events);
 private:
  struct Entry { SubscriptionToken token; ICollisionListener* listener; };
  std::vector<Entry> m_entries;
  SubscriptionToken m_next_token = 1;
  bool m_dispatching = false;
};
}
#endif
