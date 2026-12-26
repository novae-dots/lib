#include <qfileinfo.h>
#include <qlocalsocket.h>
#include <qstandardpaths.h>

#include <algorithm>
#include <array>

#include "caelestia/theme/theme.hpp"
#include "util.hpp"

namespace caelestia::theme {

using Qt::StringLiterals::operator""_s;

namespace {

struct Browser {
    QStringView command;
    QStringView profile; // Relative to the config dir
};

constexpr std::array k_browsers = {
    Browser{ .command = u"chromium", .profile = u"chromium" },
    Browser{ .command = u"brave", .profile = u"BraveSoftware/Brave-Browser" },
    Browser{ .command = u"google-chrome-stable", .profile = u"google-chrome" },
};

// Whether an instance is listening on the profile's singleton socket. The link outlives a crashed or
// killed browser, so it existing isn't enough
bool isRunning(const Browser& browser) {
    const QFileInfo link(configDir() + u'/' + browser.profile + u"/SingletonSocket"_s);
    if (!link.exists())
        return false;

    QLocalSocket socket;
    socket.connectToServer(link.canonicalFilePath());
    return socket.waitForConnected(500);
}

} // namespace

void Theme::applyChromium() const {
    const auto installed = std::ranges::any_of(k_browsers, [](const Browser& browser) {
        return !QStandardPaths::findExecutable(browser.command.toString()).isEmpty();
    });
    if (!installed)
        return;

    const auto helper = QStringLiteral(CAELESTIA_CHROMIUM_HELPER_BIN);
    if (run(u"sudo"_s, { u"-n"_s, helper, hex(m_scheme.colours.surface) }) != 0) {
        qCWarning(lcTheme) << "Failed to write chromium policy via" << helper;
        return;
    }

    // With no instance to hand the refresh to, the command becomes the browser itself and never exits,
    // which would hold the theme lock for good. Closed browsers read the policy when they next start
    for (const auto& browser : k_browsers) {
        if (isRunning(browser))
            run(browser.command.toString(), { u"--refresh-platform-policy"_s, u"--no-startup-window"_s });
    }
}

} // namespace caelestia::theme
