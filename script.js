const RadioAir = {
    devices: [],
    registerDevice(device) {
        this.devices.push(device);
    },
    broadcast(senderMac, command, data = {}) {
        // Имитируем радиоэфир: пакет долетает до всех за 5мс
        setTimeout(() => {
            this.devices.forEach(device => {
                device.onDataRecv(senderMac, command, data);
            });
        }, 5);
    },
    clear() {
        this.devices = [];
    }
};

class Esp01Secundant {
    constructor(macAddress) {
        this.mac = macAddress;
        
        // Внутренние переменные прошивки (RAM микроконтроллера)
        this.myId = 0;              
        this.gameState = "REGISTRATION"; 
        this.currentPlayerId = 1;
        this.registeredMacs = [];   
        this.playerActiveStatus = {}; 
        
        // --- НОВЫЕ ПЕРЕМЕННЫЕ ДЛЯ КОНТРОЛЯ ДОСТАВКИ И ДУБЛИКАТОВ ---
        this.myMsgCounter = 0;       // Наш собственный счётчик отправленных пакетов
        this.lastProcessedMsg = {};  // Карта [MAC-адрес -> Последний обработанный msg_id]
        this.lastReceivedCommand = "—"; // Для визуализации последнего принятого действия
        this.lastReceivedMsgId = 0;     // Для визуализации ID последнего принятого пакета
        
        this.domElement = null;
        RadioAir.registerDevice(this);
    }

    

    render(container) {
        const card = document.createElement('div');
        card.className = 'esp-device';
        card.id = `esp-${this.mac.replace(/:/g, '')}`;
        card.innerHTML = `
            <div class="mac-label">MAC: ${this.mac}</div>
            <div class="device-id">ID: Не назначен</div>
            <div class="ws2812b-led led-registration"></div>
            <div class="hardware-buttons">
                <button class="hw-btn btn-next">Зарегистрироваться</button>
                <button class="hw-btn btn-pas" disabled>GPIO2 (Пас)</button>
            </div>
            
            <div class="device-debug-stack">
                <div class="debug-title">RAM (Внутренний стек):</div>
                <div class="debug-item">my_id: <span class="ram-my-id">0</span></div>
                <div class="debug-item">current_player: <span class="ram-curr-player">1</span></div>
                
                <!-- НОВЫЕ ПОЛЯ ОТОБРАЖЕНИЯ СЧЁТЧИКОВ ПАКЕТОВ -->
                <div class="debug-item" style="color: #3498db;">TX msg_id (отправлено): <span class="ram-tx-id">0</span></div>
                <div class="debug-item" style="color: #e67e22;">RX last_packet: <span class="ram-rx-packet">—</span></div>
                
                <div class="debug-item">registered_macs[]: <br><span class="ram-macs-list">- пуст -</span></div>
                <div class="debug-item">player_active[]: <br><span class="ram-status-list">- пуст -</span></div>
            </div>
        `;
        
        card.querySelector('.btn-next').addEventListener('click', () => this.hardwareButtonClick("NEXT"));
        card.querySelector('.btn-pas').addEventListener('click', () => this.hardwareButtonClick("PAS"));
        
        this.domElement = card;
        container.appendChild(card);
        this.updateVisuals();
    }


    // Имитация физического нажатия кнопок на модуле
    hardwareButtonClick(buttonType) {
        let command = "";
        
        if (this.gameState === "REGISTRATION") {
            if (this.myId === 0) {
                command = "CMD_REG_REQUEST";
            } else if (this.myId === 1) {
                command = "CMD_START_GAME";
            }
        } 
        else if (this.gameState === "PLAYING" && this.currentPlayerId === this.myId) {
            if (buttonType === "NEXT") command = "CMD_NEXT_TURN";
            if (buttonType === "PAS") command = "CMD_PAS";
        }

        // Если действие валидно для текущего состояния — отправляем его в сеть
        if (command !== "") {
            this.myMsgCounter++; // Инкрементируем TX счетчик перед каждой отправкой
            
            // Имитируем отправку 4 копий пакета подряд (как договаривались для надежности)
            for (let i = 0; i < 4; i++) {
                RadioAir.broadcast(this.mac, command, { msg_id: this.myMsgCounter });
            }
        }
    }
    // Аналог обработчика void onDataRecv(...) на С++ в ESP
    onDataRecv(senderMac, command, data) {
        const incomingMsgId = data.msg_id;

        // Инициализируем счётчик для этого отправителя в нашей памяти, если его ещё нет
        if (!this.lastProcessedMsg[senderMac]) {
            this.lastProcessedMsg[senderMac] = 0;
        }

        // КРИТИЧЕСКАЯ ФИЛЬТРАЦИЯ ДУБЛИКАТОВ:
        // Если пришедший msg_id меньше или равен уже обработанному — полностью игнорируем пакет
        if (incomingMsgId <= this.lastProcessedMsg[senderMac]) {
            return; 
        }

        // Если пакет новый — запоминаем его msg_id как последний обработанный от данного устройства
        this.lastProcessedMsg[senderMac] = incomingMsgId;
        
        // Сохраняем данные для вывода на экран отладки
        const senderIndex = this.registeredMacs.indexOf(senderMac) + 1;
        const senderLabel = senderIndex > 0 ? `Игрок ${senderIndex}` : `Новый (${senderMac.substring(12)})`;
        this.lastReceivedCommand = command;
        this.lastReceivedMsgId = incomingMsgId;

        // ЛОГИКА ФАЗЫ РЕГИСТРАЦИИ
        if (this.gameState === "REGISTRATION") {
            if (command === "CMD_REG_REQUEST") {
                if (!this.registeredMacs.includes(senderMac)) {
                    this.registeredMacs.push(senderMac);
                    const index = this.registeredMacs.indexOf(this.mac);
                    if (index !== -1) this.myId = index + 1;
                }
            } 
            else if (command === "CMD_START_GAME") {
                if (this.registeredMacs.length > 0) {
                    this.gameState = "PLAYING";
                    this.currentPlayerId = 1;
                    this.registeredMacs.forEach((_, idx) => {
                        this.playerActiveStatus[idx + 1] = true;
                    });
                }
            }
        }
        
        // ЛОГИКА ФАЗЫ ИГРЫ
        else if (this.gameState === "PLAYING") {
            const senderId = this.registeredMacs.indexOf(senderMac) + 1;

            if (senderId === this.currentPlayerId) {
                if (command === "CMD_NEXT_TURN") {
                    this.moveToNextPlayer();
                } 
                else if (command === "CMD_PAS") {
                    this.playerActiveStatus[senderId] = false;
                    this.moveToNextPlayer();
                }
            }
        }

        this.updateVisuals();
    }

   moveToNextPlayer() {
        const total = this.registeredMacs.length;
        let next = this.currentPlayerId;
        
        for (let i = 0; i < total; i++) {
            next = (next % total) + 1; 
            if (this.playerActiveStatus[next] === true) {
                this.currentPlayerId = next;
                return;
            }
        }
        this.gameState = "ROUND_OVER";
    }

   updateVisuals() {
        if (!this.domElement) return;

        const idLabel = this.domElement.querySelector('.device-id');
        const led = this.domElement.querySelector('.ws2812b-led');
        const btnNext = this.domElement.querySelector('.btn-next');
        const btnPas = this.domElement.querySelector('.btn-pas');

        led.className = 'ws2812b-led';
        this.domElement.classList.remove('active-turn');

        if (this.gameState === "REGISTRATION") {
            btnPas.disabled = true;
            
            if (this.myId === 0) {
                idLabel.innerText = "ID: Не назначен";
                led.classList.add('led-registration');
                btnNext.innerText = "Зарегистрироваться";
                btnNext.disabled = false;
            } 
            else if (this.myId === 1) {
                idLabel.innerText = "ID: 1 (Лидер)";
                led.classList.add('led-registration'); 
                btnNext.innerText = "🚀 СТАРТ ИГРЫ";
                btnNext.disabled = false;
            } 
            else {
                idLabel.innerText = `ID: ${this.myId} (Ждет старта)`;
                led.classList.add('led-registration'); 
                btnNext.innerText = "Ожидание Лидера...";
                btnNext.disabled = true;
            }
        } 
        
        else if (this.gameState === "PLAYING") {
            if (this.myId === 0) {
                idLabel.innerText = "ЗА БОРТОМ";
                btnNext.disabled = true;
                btnPas.disabled = true;
                btnNext.innerText = "Не участвует";
                return;
            }

            idLabel.innerText = `ID: ${this.myId}`;
            
            if (this.currentPlayerId === this.myId) {
                led.classList.add('led-my-turn');
                this.domElement.classList.add('active-turn');
                btnNext.disabled = false;
                btnPas.disabled = false;
                btnNext.innerText = "Конец хода";
            } else {
                btnNext.disabled = true;
                btnPas.disabled = true;
                btnNext.innerText = "Ожидание...";
                
                if (this.playerActiveStatus[this.myId] === false) {
                    led.classList.add('led-passed');
                    idLabel.innerText = `ID: ${this.myId} (ПАС)`;
                } else {
                    led.classList.add('led-waiting');
                }
            }
        } 
        
        else if (this.gameState === "ROUND_OVER") {
            if (this.myId === 0) {
                idLabel.innerText = "ЗА БОРТОМ";
            } else {
                idLabel.innerText = `ID: ${this.myId} (Финиш)`;
            }
            led.classList.add('led-registration');
            btnNext.disabled = true;
            btnPas.disabled = true;
            btnNext.innerText = "Раунд окончен";
        }

        // === ВЫВОД СОСТОЯНИЯ СТЕКА ДАННЫХ В RAM ===
        const ramMyId = this.domElement.querySelector('.ram-my-id');
        const ramCurrPlayer = this.domElement.querySelector('.ram-curr-player');
        const ramMacsList = this.domElement.querySelector('.ram-macs-list');
        const ramStatusList = this.domElement.querySelector('.ram-status-list');
        
        // Новые элементы для отображения пакетных счетчиков
        const ramTxId = this.domElement.querySelector('.ram-tx-id');
        const ramRxPacket = this.domElement.querySelector('.ram-rx-packet');

        ramMyId.innerText = this.myId;
        ramCurrPlayer.innerText = this.gameState === "PLAYING" ? this.currentPlayerId : "—";
        
        // Обновляем счетчики пакетов на экране
        ramTxId.innerText = this.myMsgCounter;
        if (this.lastReceivedCommand !== "—") {
            ramRxPacket.innerText = `#${this.lastReceivedMsgId} (${this.lastReceivedCommand})`;
        } else {
            ramRxPacket.innerText = "—";
        }

        if (this.registeredMacs.length > 0) {
            ramMacsList.innerHTML = this.registeredMacs
                .map((mac, idx) => {
                    const isItMe = mac === this.mac ? " (я)" : "";
                    const lastId = this.lastProcessedMsg[mac] || 0;
                    // Дополнительно выводим в списке маков, какой последний msg_id мы от них приняли
                    return `[${idx + 1}]: ${mac.substring(12)}${isItMe} (rx:#${lastId})`;
                })
                .join('<br>');
        } else {
            ramMacsList.innerText = "- пуст -";
        }

        if (this.gameState !== "REGISTRATION" && this.registeredMacs.length > 0) {
            let statusHTML = "";
            for (let i = 1; i <= this.registeredMacs.length; i++) {
                const isActive = this.playerActiveStatus[i];
                const statusText = isActive ? "АКТИВЕН" : "ПАС";
                const statusClass = isActive ? "status-active" : "status-pas";
                statusHTML += `Игрок ${i}: <span class="${statusClass}">${statusText}</span><br>`;
            }
            ramStatusList.innerHTML = statusHTML;
        } else {
            ramStatusList.innerText = "- пуст -";
        }
    }
}

function generateRandomMac() {
    const hexDigits = "0123456789ABCDEF";
    let mac = "";
    for (let i = 0; i < 6; i++) {
        mac += hexDigits[Math.floor(Math.random() * 16)];
        mac += hexDigits[Math.floor(Math.random() * 16)];
        if (i < 5) mac += ":";
    }
    return mac;
}

document.addEventListener("DOMContentLoaded", () => {
    const meshContainer = document.getElementById("networkMesh");
    const addDeviceBtn = document.getElementById("addDeviceBtn");
    const resetAllBtn = document.getElementById("resetAllBtn");

    for(let i=0; i<8; i++) {
        const device = new Esp01Secundant(generateRandomMac());
        device.render(meshContainer);
    }

    addDeviceBtn.addEventListener("click", () => {
        const device = new Esp01Secundant(generateRandomMac());
        device.render(meshContainer);
    });

    resetAllBtn.addEventListener("click", () => {
        meshContainer.innerHTML = "";
        RadioAir.clear();
        for(let i=0; i<8; i++) {
            const device = new Esp01Secundant(generateRandomMac());
            device.render(meshContainer);
        }
    });
});
