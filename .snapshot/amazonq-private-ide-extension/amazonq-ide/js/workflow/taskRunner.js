class TaskRunner {
    constructor(ide) {
        this.ide = ide;
        this.tasks = new Map();
        this.runningTasks = new Map();
    }

    async init() {
        await this.loadTasks();
        this.setupUI();
    }

    async loadTasks() {
        const packageJson = await this.ide.fileManager.readFile('package.json');
        if (packageJson) {
            const pkg = JSON.parse(packageJson);
            if (pkg.scripts) {
                Object.entries(pkg.scripts).forEach(([name, command]) => {
                    this.tasks.set(name, { name, command, type: 'npm' });
                });
            }
        }
    }

    async runTask(taskName) {
        const task = this.tasks.get(taskName);
        if (!task) return;

        const taskId = Date.now();
        this.runningTasks.set(taskId, { ...task, startTime: new Date() });

        const command = task.type === 'npm' ? `npm run ${taskName}` : task.command;
        const result = await this.ide.terminalManager.execute(command);

        this.runningTasks.delete(taskId);
        this.updateUI();
        return result;
    }

    addCustomTask(name, command) {
        this.tasks.set(name, { name, command, type: 'custom' });
        this.updateUI();
    }

    setupUI() {
        const panel = document.createElement('div');
        panel.className = 'task-runner-panel';
        panel.innerHTML = `
            <div class="task-header">
                <h3>Tasks</h3>
                <button onclick="ide.taskRunner.showAddTask()">+</button>
            </div>
            <div class="task-list"></div>
        `;
        document.querySelector('.sidebar').appendChild(panel);
        this.updateUI();
    }

    updateUI() {
        const list = document.querySelector('.task-list');
        if (!list) return;

        list.innerHTML = '';
        this.tasks.forEach((task, name) => {
            const item = document.createElement('div');
            item.className = 'task-item';
            item.innerHTML = `
                <span>${name}</span>
                <button onclick="ide.taskRunner.runTask('${name}')">Run</button>
            `;
            list.appendChild(item);
        });
    }

    showAddTask() {
        const name = prompt('Task name:');
        const command = prompt('Command:');
        if (name && command) {
            this.addCustomTask(name, command);
        }
    }
}

if (typeof module !== 'undefined') module.exports = TaskRunner;
