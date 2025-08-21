function handleOrientation(event) {
    const tiltX = event.gamma || 0;
    const tiltY = event.beta || 0;

    const offsetX = tiltX * 1.5;
    const offsetY = tiltY * 0.8;

    // Mover apenas o grupo que dá profundidade no cenário
    TweenMax.set("#corals",    { x: offsetX * 0.2, y: offsetY * 0.2 });
    TweenMax.set("#darksand",  { x: offsetX * 0.4, y: offsetY * 0.4 });
}

// Compatível com Android e iOS
if (typeof DeviceOrientationEvent !== 'undefined' && typeof DeviceOrientationEvent.requestPermission === 'function') {
    // iOS (precisa pedir permissão manualmente)
    DeviceOrientationEvent.requestPermission()
        .then(permissionState => {
        if (permissionState === 'granted') {
            window.addEventListener('deviceorientation', handleOrientation);
        }
    })
    .catch(console.error);
} else {
    // ✅ Android e navegadores comuns
    window.addEventListener('deviceorientation', handleOrientation);
}
