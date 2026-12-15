/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "commandersettings.h"

#include <KConfigGroup>
#include <KSharedConfig>

namespace
{
// Not group(): <grp.h>, which the precompiled headers bring in, declares struct group.
KConfigGroup commanderGroup()
{
    return KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander"));
}
}

QVariant CommanderSettings::value(const QString &key, const QVariant &defaultValue)
{
    return commanderGroup().readEntry(key, defaultValue);
}

bool CommanderSettings::has(const QString &key)
{
    return commanderGroup().hasKey(key);
}

bool CommanderSettings::boolValue(const QString &key, bool defaultValue)
{
    return commanderGroup().readEntry(key, defaultValue);
}

int CommanderSettings::intValue(const QString &key, int defaultValue)
{
    return commanderGroup().readEntry(key, defaultValue);
}

QString CommanderSettings::stringValue(const QString &key, const QString &defaultValue)
{
    return commanderGroup().readEntry(key, defaultValue);
}

void CommanderSettings::setValue(const QString &key, const QVariant &newValue)
{
    KConfigGroup commander = commanderGroup();
    if (commander.hasKey(key) && commander.readEntry(key, QVariant(newValue.metaType())) == newValue) {
        return;
    }
    commander.writeEntry(key, newValue);
    commander.sync();
    Q_EMIT notifier()->changed(key);
}

void CommanderSettings::remove(const QString &key)
{
    KConfigGroup commander = commanderGroup();
    if (commander.hasKey(key)) {
        commander.deleteEntry(key);
        commander.sync();
        Q_EMIT notifier()->changed(key);
    }
}

CommanderSettings::Notifier *CommanderSettings::notifier()
{
    static Notifier instance;
    return &instance;
}
