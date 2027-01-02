#pragma once

#include <filesystem>
#include <vector>

/// Where the game keeps the files of this computer, the best place first: the folder OutpostCommander in the documents.
///
/// OneDrive can give two computers the same documents. Then the folder belongs to the one whose secrets are in it, and another one gets a
/// folder of its own inside it. Otherwise each would put the secrets of the other aside, and neither would be known to the server.
[[nodiscard]] const std::vector<std::filesystem::path>& GameFolders();
