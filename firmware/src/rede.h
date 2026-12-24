#pragma once
// rede.h — Wi-Fi e relógio (NTP). Dona: frente A.
void redeBegin();                    // setup(): conecta, se houver SSID
void redeTick(unsigned long agora);  // loop(): gancho da reconexão
