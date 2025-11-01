class DebugConsole {
    constructor(ide) {
        this.ide = ide;
        this.logs = [];
        this.initialize();
    }

    initialize() {
        this.interceptConsole();
        this.setupEventListeners();
    }

    interceptConsole() {
        const originalLog = console.log;
        const originalError = console.error;
        const originalWarn = console.warn;

        console.log = (...args) => {
            this.addLog('log', args.join(' '));
            originalLog.apply(console, args);
        };

        console.error = (...args) => {
            this.addLog('error', args.join(' '));
            originalError.apply(console, args);
        };

        console.warn = (...args) => {
            this.addLog('warn', args.join(' '));
            originalWarn.apply(console, args);
        };
    }

    setupEventListeners() {
        const input = document.getElementById('debug-console-input');
        if (input) {
            input.addEventListener('keypress', (e) => {
                if (e.key === 'Enter') {
                    this.executeCommand(input.value);
                    input.value = '';
                }
            });
        }
    }

    addLog(type, message) {
        this.logs.push({
            type,
            message,
            timestamp: new Date()
        });

        this.updateConsolePanel();
    }

    executeCommand(command) {
        this.addLog('command', `> ${command}`);

        try {
            const result = this.ide.debugManager.evaluateExpression(command);
            if (result.success) {
                this.addLog('result', result.result);
            } else {
                this.addLog('error', result.error);
            }
        } catch (error) {
            this.addLog('error', error.message);
        }
    }

    updateConsolePanel() {
        const container = document.getElementById('debug-console-output');
        if (!container) return;

        container.innerHTML = this.logs.map(log => `
            <div class="console-log console-${log.type}">
                <span class="log-time">${log.timestamp.toLocaleTimeString()}</span>
                <span class="log-message">${this.escapeHtml(log.message)}</span>
            </div>
        `).join('');

        container.scrollTop = container.scrollHeight;
    }

    clear() {
        this.logs = [];
        this.updateConsolePanel();
    }

    escapeHtml(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    }
}
