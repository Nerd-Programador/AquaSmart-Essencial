// Lista de cidades por estado no Brasil
const citiesData = {
    "AC": [
        { name: "Rio Branco", lat: -9.975377, lon: -67.824897 },
        { name: "Cruzeiro do Sul", lat: -7.627617, lon: -72.675578 }
    ],
    "AL": [
        { name: "Maceió", lat: -9.66599, lon: -35.735 },
        { name: "Arapiraca", lat: -9.75487, lon: -36.661 }
    ],
    "AM": [
        { name: "Manaus", lat: -3.119028, lon: -60.021731 },
        { name: "Parintins", lat: -2.62856, lon: -56.73509 }
    ],
    "AP": [
        { name: "Macapá", lat: 0.038889, lon: -51.066389 },
        { name: "Santana", lat: -0.05833, lon: -51.18111 }
    ],
    "BA": [
        { name: "Salvador", lat: -12.9777, lon: -38.5016 },
        { name: "Feira de Santana", lat: -12.26667, lon: -38.96667 },
        { name: "Vitória da Conquista", lat: -14.8615, lon: -40.8442 }
    ],
    "CE": [
        { name: "Fortaleza", lat: -3.71722, lon: -38.54306 },
        { name: "Juazeiro do Norte", lat: -7.21306, lon: -39.31528 }
    ],
    "DF": [
        { name: "Brasília", lat: -15.77972, lon: -47.92972 }
    ],
    "ES": [
        { name: "Vitória", lat: -20.3155, lon: -40.3128 },
        { name: "Vila Velha", lat: -20.3297, lon: -40.2925 }
    ],
    "GO": [
        { name: "Goiânia", lat: -16.68639, lon: -49.26417 },
        { name: "Anápolis", lat: -16.32667, lon: -48.95278 }
    ],
    "MA": [
        { name: "São Luís", lat: -2.52972, lon: -44.30278 },
        { name: "Imperatriz", lat: -5.52639, lon: -47.49167 }
    ],
    "MG": [
        { name: "Belo Horizonte", lat: -19.92083, lon: -43.93778 },
        { name: "Uberlândia", lat: -18.91861, lon: -48.27722 },
        { name: "Juiz de Fora", lat: -21.76417, lon: -43.35028 }
    ],
    "MS": [
        { name: "Campo Grande", lat: -20.44278, lon: -54.64639 },
        { name: "Dourados", lat: -22.22306, lon: -54.81278 }
    ],
    "MT": [
        { name: "Cuiabá", lat: -15.59889, lon: -56.0949 },
        { name: "Rondonópolis", lat: -16.467, lon: -54.635 }
    ],
    "PA": [
        { name: "Belém", lat: -1.45583, lon: -48.50444 },
        { name: "Santarém", lat: -2.44306, lon: -54.70833 }
    ],
    "PB": [
        { name: "João Pessoa", lat: -7.115, lon: -34.86306 },
        { name: "Campina Grande", lat: -7.23056, lon: -35.88111 }
    ],
    "PE": [
        { name: "Recife", lat: -8.05389, lon: -34.88111 },
        { name: "Olinda", lat: -8.00889, lon: -34.85528 }
    ],
    "PI": [
        { name: "Teresina", lat: -5.08917, lon: -42.80194 },
        { name: "Parnaíba", lat: -2.90472, lon: -41.77667 }
    ],
    "PR": [
        { name: "Curitiba", lat: -25.42778, lon: -49.27306 },
        { name: "Londrina", lat: -23.31028, lon: -51.16278 }
    ],
    "RJ": [
        { name: "Rio de Janeiro", lat: -22.9068, lon: -43.1729 },
        { name: "Niterói", lat: -22.88333, lon: -43.10361 }
    ],
    "RN": [
        { name: "Natal", lat: -5.795, lon: -35.20944 },
        { name: "Mossoró", lat: -5.1875, lon: -37.34417 }
    ],
    "RO": [
        { name: "Porto Velho", lat: -8.76194, lon: -63.90389 },
        { name: "Ji-Paraná", lat: -10.88528, lon: -61.95167 }
    ],
    "RR": [
        { name: "Boa Vista", lat: 2.81972, lon: -60.67333 }
    ],
    "RS": [
        { name: "Porto Alegre", lat: -30.03306, lon: -51.23 },
        { name: "Caxias do Sul", lat: -29.16778, lon: -51.17944 }
    ],
    "SC": [
        { name: "Florianópolis", lat: -27.59667, lon: -48.54917 },
        { name: "Joinville", lat: -26.30444, lon: -48.84861 }
    ],
    "SE": [
        { name: "Aracaju", lat: -10.91111, lon: -37.07167 }
    ],
    "SP": [
        { name: "São Paulo", lat: -23.55052, lon: -46.63331 },
        { name: "Campinas", lat: -22.90556, lon: -47.06083 },
        { name: "Santos", lat: -23.96083, lon: -46.33361 },
        { name: "Caieiras", lat: -23.3639, lon: -46.7408 }
    ],
    "TO": [
        { name: "Palmas", lat: -10.21278, lon: -48.36028 }
    ]
};

// Popula o select de estados
function populateStates(stateSelect, citySelect) {
    stateSelect.innerHTML = '<option value="">Selecione o estado</option>';
    for (const uf of Object.keys(citiesData)) {
        const opt = document.createElement('option');
        opt.value = uf;
        opt.textContent = uf;
        stateSelect.appendChild(opt);
    }
    stateSelect.addEventListener('change', () => {
        populateCities(stateSelect.value, citySelect);
    });
}

// Popula o select de cidades
function populateCities(state, citySelect) {
    citySelect.innerHTML = '<option value="">Selecione a cidade</option>';
    if (!state || !citiesData[state]) return;
    for (const city of citiesData[state]) {
        const opt = document.createElement('option');
        opt.value = city.name;
        opt.textContent = city.name;
        opt.dataset.lat = city.lat;
        opt.dataset.lon = city.lon;
        citySelect.appendChild(opt);
    }
}

// Seleciona a cidade com base nas coordenadas
function selectCityByCoordinates(lat, lon) {
    for (let uf in citiesData) {
        for (let city of citiesData[uf]) {
            if (Math.abs(city.lat - lat) < 0.01 && Math.abs(city.lon - lon) < 0.01) {
                document.getElementById("stateSelect").value = uf;
                populateCities(uf, document.getElementById("citySelect"));
                document.getElementById("citySelect").value = city.name;
                return;
            }
        }
    }
}
