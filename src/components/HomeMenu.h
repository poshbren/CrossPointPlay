#pragma once

#include <I18n.h>

#include <array>

#include "activities/ActivityManager.h"
#include "themes/BaseTheme.h"

// The same order drives rows, cover-grid tabs, touch actions and return focus.
struct HomeMenu {
  struct Entry {
    HomeMenuItem action;
    StrId title;
    UIIcon icon;
  };
  static constexpr int capacity = 6;
  std::array<Entry, capacity> items{};
  int count = 0;

  void build(bool plugins, bool opds) {
    count = 0;
    items[count++] = {HomeMenuItem::FILE_BROWSER, StrId::STR_BROWSE_FILES, Folder};
    items[count++] = {HomeMenuItem::LIBRARY, StrId::STR_LIBRARY, Library};
    items[count++] = {HomeMenuItem::GAMES, StrId::STR_GAMES, Dice};
    // OPDS remains under File Transfer when Plugins is enabled.
    if (plugins)
      items[count++] = {HomeMenuItem::PLUGINS, StrId::STR_PLUGINS, Plugins};
    else if (opds)
      items[count++] = {HomeMenuItem::OPDS_BROWSER, StrId::STR_OPDS_BROWSER, Book};
    items[count++] = {HomeMenuItem::FILE_TRANSFER, StrId::STR_FILE_TRANSFER, Transfer};
    items[count++] = {HomeMenuItem::SETTINGS_MENU, StrId::STR_SETTINGS_TITLE, Settings};
  }

  int indexOf(HomeMenuItem action) const {
    int fallback = 0;
    for (int i = 0; i < count; ++i) {
      if (items[i].action == action) return i;
      if (action == HomeMenuItem::OPDS_BROWSER && items[i].action == HomeMenuItem::FILE_TRANSFER) fallback = i;
    }
    return fallback;
  }
};
