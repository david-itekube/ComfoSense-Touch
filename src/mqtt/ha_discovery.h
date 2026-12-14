#ifndef HA_DISCOVERY_H
#define HA_DISCOVERY_H

#include <PubSubClient.h>

namespace comfoair {

// Publish Home Assistant MQTT Discovery configs for all ComfoAir Q entities.
// Should be called on every MQTT (re)connect in bridge (non-remote) mode.
void publishHADiscovery(PubSubClient& client);

} // namespace comfoair

#endif // HA_DISCOVERY_H
