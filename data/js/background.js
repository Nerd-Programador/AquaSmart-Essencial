TweenMax.to($("#bubble3"), 2, { y: -250, scale: 1, repeat: -1 });
TweenMax.to($("#bubble10"), 4, { y: -320, scale: 0.5, repeat: -1 });

TweenMax.to($("#bubble6"), 3, { y: -250, scale: 1.5, repeat: -1 });

TweenMax.to($("#bubble2"), 0.5, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble1"), 1, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble4"), 0.8, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble7"), 0.5, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble8"), 1, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble9"), 0.7, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble11"), 1, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});
TweenMax.to($("#bubble5"), 0.6, {
  opacity: 0,
  repeat: -1,
  repeatDelay: 1,
  yoyo: true
});

var tl = new TimelineMax({ repeat: -1 });
var tl2 = new TimelineMax({ repeat: -1, repeatDelay: 1, yoyo: true });
var tl3 = new TimelineMax({ repeat: -1, repeatDelay: 1, yoyo: true });

tl.to($("#bluelayerfront"), 4, { x: "-=100", y: "+=40", yoyo: true }).to(
  $("#bluelayerfront"),
  3,
  { x: 0, y: -20 }
);
tl2.to($("#bl2"), 4, { x: 200, y: -50 });
tl3.to($("#bl3"), 3, { y: -100 }).to($("#bl3"), 3, { y: 100 });

TweenMax.to($("#seaweed1"), 3, { x: 8, repeat: -1, yoyo: true });
TweenMax.to($("#seaweed2"), 3, {
  x: 15,
  delay: 1,
  repeat: -1,
  yoyo: true,
  scale: 0.9
});
TweenMax.to($("#seaweed3"), 3, { x: 8, delay: 0.5, repeat: -1, yoyo: true });

// --- Animação do Peixe Amarelo ---

// Cria uma linha do tempo que se repetirá para sempre
var tlYellowFish = new TimelineMax({ repeat: -1 });

var durationYellow = 12; // Duração do trajeto (em segundos)
var startXYellow = 1200; // Posição inicial fora da tela (direita)
var endXYellow = -400;  // Posição final fora da tela (esquerda)

// 1. Define a posição e orientação inicial do peixe
// O peixe começa na direita, então deve apontar para a ESQUERDA (sua direção original)
tlYellowFish.set($("#yellowfish"), { x: startXYellow, y: 100, scaleX: 1 }) // CORREÇÃO: Usamos 1 para ele apontar para a esquerda

// 2. Anima o peixe indo da direita para a esquerda
.to($("#yellowfish"), durationYellow, { x: endXYellow, ease: Linear.easeNone })

// 3. Vira o peixe para a DIREITA (instantaneamente)
// Ao chegar na esquerda, ele precisa virar para a direita para voltar
.set($("#yellowfish"), { scaleX: -1 }) // CORREÇÃO: Usamos -1 para ele apontar para a direita

// 4. Anima o peixe voltando da esquerda para a direita
.to($("#yellowfish"), durationYellow, { x: startXYellow, ease: Linear.easeNone });


// --- Animação do Peixe Rosa ---

// Cria uma linha do tempo separada para o peixe rosa
var tlPinkFish = new TimelineMax({ repeat: -1 });

var durationPink = 15; // Duração um pouco diferente para não ficarem sincronizados
var startXPink = 1200;
var endXPink = -600;

// 1. Define a posição e orientação inicial
// Começa na direita, pronto para nadar para a esquerda
tlPinkFish.set($("#pinkfish"), { x: startXPink, y: -50, scaleX: 1 }) // CORREÇÃO: Aponta para a esquerda

// 2. Anima a ida
.to($("#pinkfish"), durationPink, { x: endXPink, ease: Linear.easeNone })

// 3. Vira o peixe para a direita
.set($("#pinkfish"), { scaleX: -1 }) // CORREÇÃO: Aponta para a direita

// 4. Anima a volta
.to($("#pinkfish"), durationPink, { x: startXPink, ease: Linear.easeNone });