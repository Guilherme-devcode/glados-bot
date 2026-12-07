#pragma once
// memory.h — aprendizado da GLaDOS, persistente na flash.
// Guarda: nome do usuário, fatos ("lembre que..."), preferências,
// contagem de interações, afinidade (-100..100) e últimos tópicos.
// Armazenamento: Preferences (NVS). Nada sai do aparelho.
#include <Arduino.h>

#define MAX_FACTS 20
#define MAX_TOPICS 5

class GladosMemory {
 public:
  void begin();
  void save();  // grava tudo na flash
  void load();

  String userName() const { return userName_; }
  void setUserName(const String& name);

  // Fatos: chave curta ("comida favorita") + valor ("pizza").
  bool learnFact(const String& key, const String& value);
  String recall(const String& key) const;  // "" se não souber
  String allFacts() const;                 // "chave: valor | ..."
  int factCount() const { return factCount_; }
  bool forgetFact(const String& key);

  void setPreference(const String& key, const String& value);
  String getPreference(const String& key) const;

  void recordInteraction(bool positive);  // +afinidade se positiva
  int affinity() const { return affinity_; }
  int interactionCount() const { return interactions_; }

  void pushTopic(const String& topic);
  String lastTopics() const;

  // Resumo curto para dar contexto ao LLM (sem expor a flash inteira).
  String contextSummary() const;

 private:
  String userName_ = "Guilherme";
  String factKeys_[MAX_FACTS];
  String factValues_[MAX_FACTS];
  int factCount_ = 0;
  String prefKeys_[5];
  String prefValues_[5];
  int prefCount_ = 0;
  String topics_[MAX_TOPICS];
  int topicCount_ = 0;
  int affinity_ = 0;
  int interactions_ = 0;
};
