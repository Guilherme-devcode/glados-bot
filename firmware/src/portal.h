#pragma once
// portal.h — rede própria do robô para escolher o Wi-Fi pelo celular, sem PC.
//
// Abre sozinha sem Wi-Fi gravado ou após 3 falhas seguidas ao ligar; à mão, segurando
// UP e DOWN por 3 s ou pelo app. A senha da rede é sorteada a cada vez e só aparece na
// tela: quem não está vendo o robô não entra. Fecha sozinha em 10 min.
#include <Arduino.h>
#include <ArduinoJson.h>

void portalAbrir();
void portalFechar();
bool portalAberto();
void portalTick(unsigned long agora);

/** Redes achadas pela última busca, sem repetir nome, da mais forte para a mais fraca. */
void portalListar(JsonArray lista, int n);
