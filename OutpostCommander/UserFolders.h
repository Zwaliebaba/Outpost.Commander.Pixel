#pragma once

#include <filesystem>
#include <vector>

/// Where the game keeps what a player may want to find: OutpostCommander in their documents. Windows can protect those against programs that
/// it does not know, so the public documents are the second choice. The folders are made when they are not there, and may still refuse a file.
[[nodiscard]] std::vector<std::filesystem::path> UserFolders();
