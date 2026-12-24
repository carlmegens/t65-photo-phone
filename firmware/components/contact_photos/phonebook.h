// Reads the photo link of each contact from the VoIP Stack phonebook (LDAP).
// No ESP code in here, so it can be tested on a PC.
#pragma once

#include "ldap_protocol.h"

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace esphome::contact_photos {

struct Access {
  std::string host;
  uint16_t port;
  std::string username, password;
  std::string base_dn;      // "ou=phonebook,dc=voip"
  std::string origin;  // "http://192.168.1.10:8123": photos from anywhere else are not fetched
};

struct Link {
  std::string name;
  std::string url;
  std::string tag;  // file name of the photo; changes when the photo changes
};

enum class Result : uint8_t { OK, NO_CONNECTION, REJECTED, FAILED };

inline const char *describe(Result u) {
  switch (u) {
    case Result::OK:
      return "ok";
    case Result::NO_CONNECTION:
      return "no connection";
    case Result::REJECTED:
      return "login rejected";
    default:
      return "search failed";
  }
}

inline bool same_name(std::string_view a, std::string_view b) {
  if (a.size() != b.size())
    return false;
  for (size_t i = 0; i < a.size(); i++) {
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
      return false;
  }
  return true;
}

// Only plain contacts (ou=contact) with a photo. The link is the labeledURI value with
// the label "photo" and has to point to our own Home Assistant.
inline bool read_link(const ldap_directory::Entry &entry, const std::string &origin, Link *link) {
  static constexpr std::string_view LABEL = " photo", JPG = ".jpg";
  std::string name, url;
  bool contact = false;
  for (const auto &field : entry.attributes) {
    if (field.values.empty())
      continue;
    if (same_name(field.name, "cn")) {
      name = field.values[0];
    } else if (same_name(field.name, "ou")) {
      contact = field.values[0] == "contact";
    } else if (same_name(field.name, "labeledURI")) {
      for (const auto &value : field.values) {
        if (value.size() > LABEL.size() && std::string_view(value).substr(value.size() - LABEL.size()) == LABEL)
          url = value.substr(0, value.find(' '));
      }
    }
  }
  if (!contact || name.empty() || url.rfind(origin + "/", 0) != 0)
    return false;
  const size_t start = url.rfind('/') + 1;
  if (url.size() < start + JPG.size() + 1 || std::string_view(url).substr(url.size() - JPG.size()) != JPG)
    return false;
  link->tag = url.substr(start, url.size() - start - JPG.size());
  link->name = std::move(name);
  link->url = std::move(url);
  return true;
}

// Log in once, read everything, disconnect. links stays empty on an error.
inline Result fetch_links(phone_client::TcpStream &stream, const Access &access, std::vector<Link> *links,
                           uint32_t timeout_ms) {
  links->clear();
  if (!stream.connect(access.host, access.port, timeout_ms)) {
    stream.close();
    return Result::NO_CONNECTION;
  }
  ldap_directory::Client client(stream);
  const std::string dn = "uid=" + ldap_directory::escape_dn_value(access.username) + ",ou=accounts," + access.base_dn;
  if (!client.bind(dn, access.password, timeout_ms)) {
    const bool rejected = client.result_code() == 49;  // LDAP invalidCredentials
    stream.close();
    return rejected ? Result::REJECTED : Result::FAILED;
  }
  ldap_directory::Search search;
  search.base_dn = access.base_dn;
  search.filter = "(labeledURI=*)";
  search.attributes = {"cn", "ou", "labeledURI"};
  search.size_limit = ldap_directory::MAX_SEARCH_RESULTS;
  std::vector<Link> found;
  const bool ok = client.search_each(
      search,
      [&](ldap_directory::Entry &&entry) {
        Link link;
        if (read_link(entry, access.origin, &link))
          found.push_back(std::move(link));
        return true;
      },
      timeout_ms);
  if (ok)
    client.unbind(500);
  stream.close();
  if (!ok)
    return Result::FAILED;
  *links = std::move(found);
  return Result::OK;
}

}  // namespace esphome::contact_photos
