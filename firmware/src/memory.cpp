// memory.cpp — aprendizado persistente com Preferences (NVS).
#include "memory.h"
#include <Preferences.h>
#include "config.h"

static Preferences prefs;

void GladosMemory::begin() {
  load();
}

void GladosMemory::load() {
  prefs.begin("glados", true);  // read-only
  userName_ = prefs.getString("nome", DEFAULT_USER_NAME);
  affinity_ = prefs.getInt("afinidade", 0);
  interactions_ = prefs.getInt("interacoes", 0);
  factCount_ = prefs.getInt("n_fatos", 0);
  if (factCount_ > MAX_FACTS) factCount_ = MAX_FACTS;
  for (int i = 0; i < factCount_; i++) {
    factKeys_[i] = prefs.getString(("fk" + String(i)).c_str(), "");
    factValues_[i] = prefs.getString(("fv" + String(i)).c_str(), "");
  }
  prefCount_ = prefs.getInt("n_prefs", 0);
  if (prefCount_ > 5) prefCount_ = 5;
  for (int i = 0; i < prefCount_; i++) {
    prefKeys_[i] = prefs.getString(("pk" + String(i)).c_str(), "");
    prefValues_[i] = prefs.getString(("pv" + String(i)).c_str(), "");
  }
  prefs.end();
}

void GladosMemory::save() {
  prefs.begin("glados", false);
  prefs.putString("nome", userName_);
  prefs.putInt("afinidade", affinity_);
  prefs.putInt("interacoes", interactions_);
  prefs.putInt("n_fatos", factCount_);
  for (int i = 0; i < factCount_; i++) {
    prefs.putString(("fk" + String(i)).c_str(), factKeys_[i]);
    prefs.putString(("fv" + String(i)).c_str(), factValues_[i]);
  }
  prefs.putInt("n_prefs", prefCount_);
  for (int i = 0; i < prefCount_; i++) {
    prefs.putString(("pk" + String(i)).c_str(), prefKeys_[i]);
    prefs.putString(("pv" + String(i)).c_str(), prefValues_[i]);
  }
  prefs.end();
}

void GladosMemory::setUserName(const String& name) {
  if (name.length() == 0) return;
  userName_ = name;
  save();
}

bool GladosMemory::learnFact(const String& key, const String& value) {
  String k = key;
  k.toLowerCase();
  k.trim();
  for (int i = 0; i < factCount_; i++) {
    if (factKeys_[i] == k) {  // atualiza um fato que já existe
      factValues_[i] = value;
      save();
      return true;
    }
  }
  if (factCount_ >= MAX_FACTS) return false;  // cheio: apague um fato
  factKeys_[factCount_] = k;
  factValues_[factCount_] = value;
  factCount_++;
  save();
  return true;
}

String GladosMemory::recall(const String& key) const {
  String k = key;
  k.toLowerCase();
  k.trim();
  for (int i = 0; i < factCount_; i++)
    if (factKeys_[i] == k) return factValues_[i];
  return "";
}

String GladosMemory::allFacts() const {
  if (factCount_ == 0) return "";
  String out;
  for (int i = 0; i < factCount_; i++) {
    if (i) out += " | ";
    out += factKeys_[i] + ": " + factValues_[i];
  }
  return out;
}

bool GladosMemory::forgetFact(const String& key) {
  String k = key;
  k.toLowerCase();
  k.trim();
  for (int i = 0; i < factCount_; i++) {
    if (factKeys_[i] == k) {
      for (int j = i + 1; j < factCount_; j++) {
        factKeys_[j - 1] = factKeys_[j];
        factValues_[j - 1] = factValues_[j];
      }
      factCount_--;
      save();
      return true;
    }
  }
  return false;
}

void GladosMemory::setPreference(const String& key, const String& value) {
  String k = key;
  k.toLowerCase();
  for (int i = 0; i < prefCount_; i++)
    if (prefKeys_[i] == k) { prefValues_[i] = value; save(); return; }
  if (prefCount_ >= 5) return;
  prefKeys_[prefCount_] = k;
  prefValues_[prefCount_] = value;
  prefCount_++;
  save();
}

String GladosMemory::getPreference(const String& key) const {
  String k = key;
  k.toLowerCase();
  for (int i = 0; i < prefCount_; i++)
    if (prefKeys_[i] == k) return prefValues_[i];
  return "";
}

void GladosMemory::recordInteraction(bool positive) {
  interactions_++;
  affinity_ += positive ? 2 : -1;
  if (affinity_ > 100) affinity_ = 100;
  if (affinity_ < -100) affinity_ = -100;
  save();
}

void GladosMemory::pushTopic(const String& topic) {
  if (topicCount_ < MAX_TOPICS) topics_[topicCount_++] = topic;
  else {
    for (int i = 1; i < MAX_TOPICS; i++) topics_[i - 1] = topics_[i];
    topics_[MAX_TOPICS - 1] = topic;
  }
}

String GladosMemory::lastTopics() const {
  String out;
  for (int i = 0; i < topicCount_; i++) {
    if (i) out += ", ";
    out += topics_[i];
  }
  return out;
}

String GladosMemory::contextSummary() const {
  String out = "Usuário: " + userName_ + ". Interações: " +
               String(interactions_) + ". Afinidade: " + String(affinity_) + ".";
  String facts = allFacts();
  if (facts.length() > 0) out += " Fatos: " + facts + ".";
  String topics = lastTopics();
  if (topics.length() > 0) out += " Últimos assuntos: " + topics + ".";
  return out;
}
