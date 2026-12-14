/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "morfgateway/ModuleRegistry.h"
#include "morfgateway/IModule.h"

namespace morfgateway {

ModuleRegistry::ModuleRegistry(QObject* parent) : QObject(parent) {}
ModuleRegistry::~ModuleRegistry() = default;

void ModuleRegistry::add(IModule* module) {
    if (!module)
        return;
    module->setParent(this);
    m_modules.push_back(module);
    connect(module, &IModule::updated, this, &ModuleRegistry::updated);
}

void ModuleRegistry::startAll() { for (IModule* m : m_modules) m->start(); }
void ModuleRegistry::stopAll()  { for (IModule* m : m_modules) m->stop(); }
int  ModuleRegistry::count() const { return m_modules.size(); }

QJsonArray ModuleRegistry::modulesJson() const {
    QJsonArray arr;
    for (const IModule* m : m_modules) {
        QJsonObject o;
        o["id"]     = m->id();
        o["type"]   = m->type();
        o["status"] = m->statusJson();
        arr.append(o);
    }
    return arr;
}

QJsonObject ModuleRegistry::moduleJson(const QString& id, bool* found) const {
    for (const IModule* m : m_modules) {
        if (m->id() == id) {
            if (found) *found = true;
            QJsonObject o;
            o["id"]     = m->id();
            o["type"]   = m->type();
            o["status"] = m->statusJson();
            return o;
        }
    }
    if (found) *found = false;
    return QJsonObject{};
}

QJsonObject ModuleRegistry::metrics() const {
    // Resume de /status : l'etat de chaque module, fusionne a plat (les cles de
    // DiscoveryModule : listening, services_known, services_online).
    QJsonObject m;
    for (const IModule* mod : m_modules) {
        const QJsonObject st = mod->statusJson();
        for (auto it = st.constBegin(); it != st.constEnd(); ++it)
            m[it.key()] = it.value();
    }
    return m;
}

QString ModuleRegistry::state() const {
    if (m_modules.isEmpty())
        return QStringLiteral("starting");
    // « warning » si un module declare ne plus ecouter : la passerelle tourne mais
    // ne decouvre plus rien (port UDP pris). Jamais « ok » en silence.
    for (const IModule* mod : m_modules)
        if (mod->statusJson().value("listening").toBool(true) == false)
            return QStringLiteral("warning");
    return QStringLiteral("ok");
}

QJsonObject ModuleRegistry::activity() const {
    // Le premier module qui declare une activite en cours l'emporte. Le contrat
    // `activity/1` prevoit une activite courante par service (objet unique).
    for (IModule* m : m_modules) {
        const QJsonObject a = m->activityJson();
        if (!a.isEmpty())
            return a;
    }
    return {};
}

} // namespace morfgateway
