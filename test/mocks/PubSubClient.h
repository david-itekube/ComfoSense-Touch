#ifndef MOCK_PUBSUBCLIENT_H
#define MOCK_PUBSUBCLIENT_H

#include <stdint.h>
#include <string>
#include <vector>

struct MockPublishedMessage {
  std::string topic;
  std::string payload;
  bool retained;
};

class PubSubClient {
public:
  std::vector<MockPublishedMessage> published;

  bool publish(const char* topic, const char* payload, bool retained = false) {
    published.push_back({topic ? topic : "", payload ? payload : "", retained});
    return true;
  }

  bool loop() { return true; }
};

#endif // MOCK_PUBSUBCLIENT_H
