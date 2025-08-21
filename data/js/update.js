// Reutilizar todo o JavaScript original com adaptações para o novo design
const folderInput = document.getElementById('folderInput');
const uploadButton = document.getElementById('uploadButton');
const cancelButton = document.getElementById('cancelButton');
const resetButton = document.getElementById('resetButton');
const fileListDiv = document.getElementById('fileList');
const totalSizeInfoDiv = document.getElementById('totalSizeInfo');
const statusDiv = document.getElementById('status');
const progressContainer = document.getElementById('progressContainer');
const progressBar = document.getElementById('progressBar');
const validationMessagesDiv = document.getElementById('validationMessages');
const validationMessagesUl = validationMessagesDiv.querySelector('ul');
const ipStatusSpan = document.getElementById('ipStatus');
const connStatusSpan = document.getElementById('connStatus');
const fsStatusSpan = document.getElementById('fsStatus');
const uploadArea = document.getElementById('uploadArea');
const uptimeStatusSpan = document.getElementById('uptimeStatus');

let filesToUpload = [];
let currentUploadXHR = null;
let cancelUploadFlag = false;

// Configurações de validação
const MAX_FILE_SIZE_MB = 5;
const MAX_TOTAL_SIZE_MB = 50;
const ALLOWED_FILE_TYPES = [];
const MAX_FILE_SIZE_BYTES = MAX_FILE_SIZE_MB * 1024 * 1024;
const MAX_TOTAL_SIZE_BYTES = MAX_TOTAL_SIZE_MB * 1024 * 1024;

let socket;
function connectWebSocket() {
    socket = new WebSocket(`ws://${window.location.hostname}:81/`);
    socket.onopen = () => console.log("WebSocket para progresso conectado.");
    socket.onclose = () => setTimeout(connectWebSocket, 3000);
}
connectWebSocket(); // Inicia a conexão

function sendWsCommand(command) {
    if (socket && socket.readyState === WebSocket.OPEN) {
        socket.send(command);
    }
}

// 🔁 Ativar ou desativar o modo de simulação da árvore de arquivos
let modoSimulador = false;

// --- FUNÇÃO PARA ATUALIZAR O UPTIME ---
function updateUptime() {
    fetch('/uptime')
        .then(response => {
            if (!response.ok) throw new Error('Falha ao buscar uptime');
            return response.json();
        })
        .then(data => {
            if (data.uptime) {
                uptimeStatusSpan.textContent = data.uptime;
            }
        })
        .catch(error => {
            uptimeStatusSpan.textContent = "Erro";
            console.error("Erro ao atualizar uptime:", error);
        });
}

// Função para mostrar toast
function showToast(message, type = 'info') {
    const toast = document.getElementById('toast');
    const messageEl = toast.querySelector('.toast-message');

    messageEl.textContent = message;
    toast.className = `toast ${type} show`;

    setTimeout(() => {
        toast.classList.remove('show');
    }, 3000);
}

// Função para buscar versão do sistema
function fetchSystemVersion() {
    // Primeiro tenta buscar de um endpoint específico de versão
    fetch('/version', { method: 'GET', cache: 'no-cache' })
        .then(response => {
            if (response.ok) {
                return response.json();
            } else {
                throw new Error(`HTTP error! status: ${response.status}`);
            }
        })
        .then(data => {
            // Espera um JSON como: {"version": "ESP32 LittleFS v4.1", "build": "2024-01-15", "hardware": "ESP32"}
            const versionElement = document.getElementById('systemVersion');
            if (data.version) {
                versionElement.textContent = data.version;
            } else if (data.firmware) {
                versionElement.textContent = data.firmware;
            } else {
                versionElement.textContent = 'Versão não encontrada';
            }
        })
        .catch(error => {
            console.log('Endpoint /version não disponível, tentando /info...');

            // Fallback: tenta buscar de um endpoint de informações gerais
            fetch('/info', { method: 'GET', cache: 'no-cache' })
                .then(response => {
                    if (response.ok) {
                        return response.json();
                    } else {
                        throw new Error(`HTTP error! status: ${response.status}`);
                    }
                })
                .then(data => {
                    const versionElement = document.getElementById('systemVersion');
                    if (data.version) {
                        versionElement.textContent = data.version;
                    } else if (data.firmware) {
                        versionElement.textContent = data.firmware;
                    } else if (data.system) {
                        versionElement.textContent = data.system;
                    } else {
                        versionElement.textContent = 'Erro'; // Fallback padrão
                    }
                })
                .catch(error => {
                    console.log('Endpoint /info não disponível, tentando /status...');

                    // Segundo fallback: tenta buscar de um endpoint de status
                    fetch('/status', { method: 'GET', cache: 'no-cache' })
                        .then(response => {
                            if (response.ok) {
                                return response.json();
                            } else {
                                throw new Error(`HTTP error! status: ${response.status}`);
                            }
                        })
                        .then(data => {
                            const versionElement = document.getElementById('systemVersion');
                            if (data.version) {
                                versionElement.textContent = data.version;
                            } else if (data.firmware) {
                                versionElement.textContent = data.firmware;
                            } else {
                                versionElement.textContent = 'Erro'; // Fallback padrão
                            }
                        })
                        .catch(error => {
                            console.error('Erro ao buscar versão do sistema:', error);
                            document.getElementById('systemVersion').textContent = 'Erro'; // Fallback padrão
                        });
                });
        });
}

// Funções do Modal de Árvore de Arquivos
function openFileTreeModal() {
    const modal = document.getElementById('fileTreeModal');
    modal.classList.add('show');
    document.body.style.overflow = 'hidden';
    loadFileTree();
}

function closeFileTreeModal() {
    const modal = document.getElementById('fileTreeModal');
    modal.classList.remove('show');
    document.body.style.overflow = '';
}

function refreshFileTree() {
    loadFileTree();
}

async function loadFileTree() {
    const fileTreeContent = document.getElementById('fileTreeContent');
    const fileCountSpan = document.getElementById('fileCount');
    const totalSizeSpan = document.getElementById('totalSize');
    const refreshBtn = document.getElementById('refreshBtn');

    // Mostrar loading
    fileTreeContent.innerHTML = `
        <div class="loading-spinner">
            <div class="spinner"></div>
            <p>Carregando arquivos...</p>
        </div>
    `;
    refreshBtn.disabled = false;

    try {
        let data;

        if (modoSimulador) {
            // ✅ Dados falsos para simulação
            data = {
                files: Array.from({ length: 80 }, (_, i) => ({
                    path: `/pasta/arquivo_${String(i + 1).padStart(3, '0')}.txt`,
                    size: Math.floor(Math.random() * 5000 + 1000) // entre 1KB e 6KB
                }))
            };
        } else {
            // 🌐 Modo real: tenta acessar a API do ESP32
            const response = await fetch('/files'); // ou /list, /dir, etc.
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            data = await response.json();
        }

        // Renderiza a árvore com os dados recebidos
        renderFileTree(data, fileTreeContent, fileCountSpan, totalSizeSpan);
    } catch (error) {
        fileTreeContent.innerHTML = `
            <div class="file-tree-error">
                <p>Erro ao carregar arquivos</p>
                <p style="font-size: 0.875rem; margin-top: 8px;">${error.message}</p>
            </div>
        `;
        fileCountSpan.textContent = '0 arquivos';
        totalSizeSpan.textContent = '0 Bytes';
    } finally {
        refreshBtn.disabled = true;
    }
}

function toggleSimulador() {
    modoSimulador = !modoSimulador;
    alert(`Modo ${modoSimulador ? 'SIMULAÇÃO' : 'REAL'} ativado`);
    loadFileTree(); // recarrega lista com base no modo novo
}

function renderFileTree(data, container, fileCountSpan, totalSizeSpan) {
    let files = [];
    let totalSize = 0;

    // Normalizar diferentes formatos de resposta
    if (Array.isArray(data)) {
        files = data;
    } else if (data.files && Array.isArray(data.files)) {
        files = data.files;
    } else if (data.list && Array.isArray(data.list)) {
        files = data.list;
    } else if (data.directory && Array.isArray(data.directory)) {
        files = data.directory;
    } else {
        // Tentar extrair arquivos de qualquer propriedade que seja um array
        for (const key in data) {
            if (Array.isArray(data[key])) {
                files = data[key];
                break;
            }
        }
    }

    if (files.length === 0) {
        container.innerHTML = `
                    <div class="file-tree-empty">
                        <p>Nenhum arquivo encontrado na Flash</p>
                    </div>
                `;
        fileCountSpan.textContent = '0 arquivos';
        totalSizeSpan.textContent = '0 Bytes';
        return;
    }

    // Organizar arquivos em estrutura de árvore
    const fileTree = organizeFilesIntoTree(files);

    // Calcular estatísticas
    files.forEach(file => {
        if (file.size !== undefined) {
            totalSize += file.size;
        } else if (file.bytes !== undefined) {
            totalSize += file.bytes;
        }
    });

    // Renderizar árvore
    const treeHTML = renderTreeHTML(fileTree);
    container.innerHTML = treeHTML;

    // Atualizar estatísticas
    fileCountSpan.textContent = `${files.length} arquivo${files.length !== 1 ? 's' : ''}`;
    totalSizeSpan.textContent = formatBytes(totalSize);
}

function organizeFilesIntoTree(files) {
    const tree = {};

    files.forEach(file => {
        let path = file.path || file.name || file.filename || '';
        let size = file.size || file.bytes || 0;

        // Remover barra inicial se existir
        if (path.startsWith('/')) {
            path = path.substring(1);
        }

        const parts = path.split('/');
        let current = tree;

        // Criar estrutura de pastas
        for (let i = 0; i < parts.length - 1; i++) {
            const part = parts[i];
            if (!current[part]) {
                current[part] = { type: 'folder', children: {} };
            }
            current = current[part].children;
        }

        // Adicionar arquivo
        const fileName = parts[parts.length - 1];
        current[fileName] = {
            type: 'file',
            size: size,
            path: file.path || file.name || file.filename || ''
        };
    });

    return tree;
}

function renderTreeHTML(tree, indent = 0) {
    let html = '';

    // Ordenar: pastas primeiro, depois arquivos
    const entries = Object.entries(tree).sort(([a, dataA], [b, dataB]) => {
        if (dataA.type === 'folder' && dataB.type === 'file') return -1;
        if (dataA.type === 'file' && dataB.type === 'folder') return 1;
        return a.localeCompare(b);
    });

    entries.forEach(([name, data]) => {
        const indentHTML = '<div class="file-tree-indent"></div>'.repeat(indent);

        if (data.type === 'folder') {
            html += `
                        <div class="file-tree-item folder">
                            ${indentHTML}
                            <svg class="file-tree-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                                <path d="M22 19a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2z"/>
                            </svg>
                            <span class="file-tree-name">${name}</span>
                        </div>
                    `;
            html += renderTreeHTML(data.children, indent + 1);
        } else {
            html += `
                        <div class="file-tree-item file">
                            ${indentHTML}
                            <svg class="file-tree-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                                <path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/>
                                <polyline points="14,2 14,8 20,8"/>
                            </svg>
                            <span class="file-tree-name">${name}</span>
                            <span class="file-tree-size">${formatBytes(data.size)}</span>
                        </div>
                    `;
        }
    });

    return html;
}

// Event listeners para o modal
document.addEventListener('click', function (event) {
    const modal = document.getElementById('fileTreeModal');
    if (event.target === modal) {
        closeFileTreeModal();
    }
});

document.addEventListener('keydown', function (event) {
    if (event.key === 'Escape') {
        const modal = document.getElementById('fileTreeModal');
        if (modal.classList.contains('show')) {
            closeFileTreeModal();
        }
    }
});

// Inicialização da página
function initializeHeaderInfo() {
    // Atualiza os spans com os IDs corretos do seu novo HTML
    const ipStatusSpan = document.getElementById('ipStatus');
    const connStatusSpan = document.getElementById('connStatus');
    const uptimeStatusSpan = document.getElementById('uptimeStatus');
    const fsStatusSpan = document.getElementById('fsStatus');

    ipStatusSpan.textContent = location.hostname || "localhost";

    // Placeholder para o novo campo de Uptime
    uptimeStatusSpan.textContent = "N/A";

    // Função para checar a conexão com o ESP
    function checkESP32Connection() {
        fetch('/ping', { method: 'GET', cache: 'no-cache' })
            .then(response => {
                if (response.ok) {
                    connStatusSpan.textContent = "✅ ESP Online";
                    connStatusSpan.className = "status-value status-active";
                } else {
                    connStatusSpan.textContent = `⚠️ ESP (Erro ${response.status})`;
                    connStatusSpan.className = "status-value";
                }
            })
            .catch(error => {
                connStatusSpan.textContent = "❌ ESP Offline";
                connStatusSpan.className = "status-value";
                console.error('Falha na conexão com ESP:', error);
            });
    }

    // Chama a função para verificar a conexão com o ESP32
    checkESP32Connection();
    updateUptime();

    // Função para buscar informações do sistema de arquivos
    fetch('/fsinfo')
        .then(response => {
            if (!response.ok) {
                throw new Error(`HTTP error! status: ${response.status}`);
            }
            return response.json();
        })
        .then(data => {
            const totalFormatted = formatBytes(data.total);
            const freeFormatted = formatBytes(data.livre);
            fsStatusSpan.textContent = `${freeFormatted} livres / ${totalFormatted}`;
            // A linha que causava o erro (referência a 'freeSpace') foi removida.
        })
        .catch(error => {
            fsStatusSpan.textContent = 'Erro ao obter info';
            console.error('Erro ao buscar /fsinfo:', error);
        });
}

// Função para formatar bytes
function formatBytes(bytes, decimals = 2) {
    if (!+bytes) return '0 Bytes';
    const k = 1024;
    const dm = decimals < 0 ? 0 : decimals;
    const sizes = ['Bytes', 'KB', 'MB', 'GB', 'TB', 'PB', 'EB', 'ZB', 'YB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return `${parseFloat((bytes / Math.pow(k, i)).toFixed(dm))} ${sizes[i]}`;
}

// Validação de arquivos
function displayValidationErrors(errors) {
    validationMessagesUl.innerHTML = '';
    if (errors.length > 0) {
        errors.forEach(err => {
            const li = document.createElement('li');
            li.textContent = err;
            validationMessagesUl.appendChild(li);
        });
        validationMessagesDiv.style.display = 'block';
        uploadButton.disabled = true;
    } else {
        validationMessagesDiv.style.display = 'none';
        uploadButton.disabled = filesToUpload.length === 0;
    }
}

function validateFiles(files) {
    const errors = [];
    let totalSize = 0;

    if (files.length === 0) {
        return errors;
    }

    files.forEach(file => {
        const displayPath = file.webkitRelativePath || file.name;
        if (MAX_FILE_SIZE_BYTES > 0 && file.size > MAX_FILE_SIZE_BYTES) {
            errors.push(`Arquivo "${displayPath}" (${formatBytes(file.size)}) excede o máx. de ${formatBytes(MAX_FILE_SIZE_BYTES)}.`);
        }
        if (ALLOWED_FILE_TYPES.length > 0 && !ALLOWED_FILE_TYPES.includes(file.type)) {
            errors.push(`Arquivo "${displayPath}" possui tipo não permitido (${file.type || 'desconhecido'}).`);
        }
        totalSize += file.size;
    });

    if (MAX_TOTAL_SIZE_BYTES > 0 && totalSize > MAX_TOTAL_SIZE_BYTES) {
        errors.push(`Tamanho total da pasta (${formatBytes(totalSize)}) excede o limite de ${formatBytes(MAX_TOTAL_SIZE_BYTES)}.`);
    }
    return errors;
}

// Manipulação de seleção de pasta
function handleFolderSelection(event) {
    filesToUpload = Array.from(event.target.files);
    validationMessagesDiv.style.display = 'none';
    validationMessagesUl.innerHTML = '';
    statusDiv.style.display = 'none';
    progressContainer.style.display = 'none';
    progressBar.style.width = '0%';
    totalSizeInfoDiv.style.display = 'none';
    totalSizeInfoDiv.innerHTML = '';

    if (filesToUpload.length > 0) {
        const validationErrors = validateFiles(filesToUpload);
        if (validationErrors.length > 0) {
            // Mostrar lista de arquivos mesmo com erros
            showFileList();
            fileListDiv.innerHTML = `<div class="file-list"><h4 style="margin-bottom: var(--spacing-md); color: var(--error);">Seleção contém erros de validação (${filesToUpload.length} arquivos)</h4></div>`;
            displayValidationErrors(validationErrors);
            uploadButton.disabled = true;
            return;
        }

        // Ocultar área de upload e mostrar lista de arquivos
        showFileList();

        let fileListHTML = `<div class="file-list"><h4 style="margin-bottom: var(--spacing-md); color: var(--text-primary);">Arquivos selecionados (${filesToUpload.length}):</h4>`;
        let totalSize = 0;
        filesToUpload.forEach((file, index) => {
            const displayPath = file.webkitRelativePath || file.name;
            fileListHTML += `<div class="file-item" id="file-item-${index}">
                        <span>${displayPath} (${formatBytes(file.size)})</span>
                        <span id="file-status-${index}"></span>
                    </div>`;
            totalSize += file.size;
        });
        fileListHTML += `</div>`;
        fileListDiv.innerHTML = fileListHTML;

        totalSizeInfoDiv.innerHTML = `<strong>Tamanho total:</strong> ${formatBytes(totalSize)}`;
        totalSizeInfoDiv.style.display = 'block';

        uploadButton.disabled = false;
        showToast(`${filesToUpload.length} arquivos selecionados`, 'success');
    } else {
        // Mostrar área de upload se não há arquivos
        showUploadArea();
        uploadButton.disabled = true;
    }
}

// Reset da seleção
function handleResetSelection() {
    folderInput.value = null;
    filesToUpload = [];

    // Mostrar área de upload e ocultar lista de arquivos
    showUploadArea();

    totalSizeInfoDiv.innerHTML = '';
    totalSizeInfoDiv.style.display = 'none';
    validationMessagesDiv.style.display = 'none';
    validationMessagesUl.innerHTML = '';
    statusDiv.style.display = 'none';
    progressContainer.style.display = 'none';
    progressBar.style.width = '0%';
    uploadButton.disabled = true;
    cancelButton.style.display = 'none';
    showToast('Seleção limpa', 'info');
}

// Upload de arquivos
async function prepareAndStartUpload() {
    if (filesToUpload.length === 0) {
        showToast('Por favor, selecione uma pasta primeiro.', 'warning');
        return;
    }

    const validationErrors = validateFiles(filesToUpload);
    if (validationErrors.length > 0) {
        displayValidationErrors(validationErrors);
        showToast('Existem erros de validação. Corrija-os antes de fazer o upload.', 'error');
        return;
    }

    uploadButton.disabled = true;
    resetButton.disabled = true;
    folderInput.disabled = true;
    cancelButton.style.display = 'inline-block';
    cancelUploadFlag = false;

    statusDiv.style.display = 'block';
    progressContainer.style.display = 'block';
    statusDiv.className = 'status-message status-info';
    statusDiv.textContent = 'Iniciando upload...';
    progressBar.style.width = '0%';

    // Limpa o status de cada arquivo antes de iniciar o upload
    filesToUpload.forEach((_, index) => {
        const statusSpan = document.getElementById(`file-status-${index}`);
        if (statusSpan) statusSpan.textContent = '';
        const itemDiv = document.getElementById(`file-item-${index}`);
        if (itemDiv) {
            itemDiv.classList.remove('success', 'error');
        }
    });

    await performUploads();
}

async function performUploads() {
    let filesUploadedCount = 0;
    let errorsCount = 0;
    const errorDetailsAccumulator = [];

    for (let i = 0; i < filesToUpload.length; i++) {
        if (cancelUploadFlag) {
            statusDiv.className = 'status-message status-warning';
            statusDiv.textContent = `Upload cancelado pelo usuário. ${filesUploadedCount} arquivos enviados, ${errorsCount} erros.`;
            break;
        }

        const file = filesToUpload[i];
        const filePath = file.webkitRelativePath || file.name;
        const pathParts = filePath.split('/');
        const targetPath = '/' + (file.webkitRelativePath || file.name);
        //const targetPath = '/' + (pathParts.length > 1 ? pathParts.slice(1).join('/') : file.name);

        const fileItemDiv = document.getElementById(`file-item-${i}`);
        const fileStatusSpan = document.getElementById(`file-status-${i}`);

        statusDiv.textContent = `Enviando ${i + 1}/${filesToUpload.length}: ${filePath}`;

        try {
            await uploadSingleFile(file, targetPath);
            filesUploadedCount++;
            if (fileItemDiv) fileItemDiv.classList.add('success');
            if (fileStatusSpan) fileStatusSpan.textContent = '✅';
        } catch (error) {
            console.error(`Erro ao enviar ${filePath}:`, error);
            errorsCount++;
            errorDetailsAccumulator.push(`Falha ao enviar ${filePath}: ${error.message || 'Erro desconhecido'}`);
            if (fileItemDiv) fileItemDiv.classList.add('error');
            if (fileStatusSpan) fileStatusSpan.textContent = '❌';
        }
        progressBar.style.width = `${((i + 1) / filesToUpload.length) * 100}%`;
    }

    uploadButton.disabled = filesToUpload.length === 0;
    resetButton.disabled = false;
    folderInput.disabled = false;
    cancelButton.style.display = 'none';
    currentUploadXHR = null;

    if (cancelUploadFlag) return;

    if (errorsCount === 0 && filesUploadedCount > 0) {
        statusDiv.textContent = `Upload concluído! ${filesUploadedCount} arquivos enviados com sucesso.`;
        statusDiv.className = 'status-message status-success';
        showToast('Upload concluído! Reiniciando...', 'success');
    } else if (errorsCount > 0) {
        let errorMsg = `Upload concluído com ${errorsCount} erro(s). ${filesUploadedCount} arquivo(s) enviado(s) com sucesso.`;
        statusDiv.innerHTML = errorMsg;
        statusDiv.className = 'status-message status-error';
        showToast(`Upload concluído com ${errorsCount} erro(s)`, 'warning');
    }
}

function uploadSingleFile(file, targetPath) {
    return new Promise((resolve, reject) => {
        if (!targetPath.startsWith('/')) {
            targetPath = '/' + targetPath; // Garante que o caminho comece com '/'
        }

        // Verifica se o arquivo é válido
        const formData = new FormData();
        formData.append('upload', file, file.name);

        currentUploadXHR = new XMLHttpRequest();
        currentUploadXHR.open('POST', '/upload', true);
        currentUploadXHR.setRequestHeader('X-Target-Path', encodeURIComponent(targetPath));

        // Adiciona um listener para o evento de progresso do upload
        currentUploadXHR.upload.addEventListener("progress", function (e) {
            if (e.lengthComputable) {
                const percentage = Math.round((e.loaded * 100) / e.total);
                // Envia o progresso para o ESP32 via WebSocket
                sendWsCommand(`UPLOAD_PROGRESS:${percentage}`);
            }
        });

        currentUploadXHR.onload = function () {
            if (this.status === 200) {
                sendWsCommand(`UPLOAD_PROGRESS:100`); // Garante que chegue a 100%
                resolve(this.responseText);
            } else {
                sendWsCommand(`UPLOAD_PROGRESS:-1`); // Envia -1 em caso de erro
                reject(new Error(`${this.status}: ${this.responseText || 'Erro no servidor ESP'}`));
            }
        };
        currentUploadXHR.onerror = function () {
            reject(new Error('Erro de rede ou ESP indisponível'));
        };
        currentUploadXHR.onabort = function () {
            reject(new Error('Upload abortado pelo usuário'));
        };
        currentUploadXHR.send(formData);
    });
}

function handleCancelUpload() {
    if (currentUploadXHR) {
        cancelUploadFlag = true;
        currentUploadXHR.abort();
        showToast('Upload cancelado', 'warning');
    } else {
        cancelUploadFlag = true;
        statusDiv.className = 'status-message status-warning';
        statusDiv.textContent = 'Upload cancelado.';
        uploadButton.disabled = filesToUpload.length === 0;
        resetButton.disabled = false;
        folderInput.disabled = false;
        cancelButton.style.display = 'none';
    }
}

// Event listeners
folderInput.addEventListener('change', handleFolderSelection);
uploadButton.addEventListener('click', prepareAndStartUpload);
cancelButton.addEventListener('click', handleCancelUpload);
resetButton.addEventListener('click', handleResetSelection);

// Drag and drop
uploadArea.addEventListener('dragover', (e) => {
    e.preventDefault();
    uploadArea.classList.add('dragover');
});

uploadArea.addEventListener('dragleave', () => {
    uploadArea.classList.remove('dragover');
});

uploadArea.addEventListener('drop', (e) => {
    e.preventDefault();
    uploadArea.classList.remove('dragover');

    const files = Array.from(e.dataTransfer.files);
    if (files.length > 0) {
        // Simular seleção de pasta
        folderInput.files = e.dataTransfer.files;
        handleFolderSelection({ target: { files: e.dataTransfer.files } });
    }
});

// Inicialização
document.addEventListener('DOMContentLoaded', () => {
    initializeHeaderInfo();
    fetchSystemVersion(); // Buscar versão do sistema
    uploadButton.disabled = true;
    totalSizeInfoDiv.style.display = 'none';

    // Garantir que a área de upload seja mostrada por padrão
    showUploadArea();

    setInterval(updateUptime, 10000); // Atualiza a cada 10 segundos
});


// Função para mostrar a área de upload e ocultar a lista de arquivos
function showUploadArea() {
    uploadArea.style.display = 'block';
    fileListDiv.style.display = 'none';
}

// Função para ocultar a área de upload e mostrar a lista de arquivos
function showFileList() {
    uploadArea.style.display = 'none';
    fileListDiv.style.display = 'block';
}

