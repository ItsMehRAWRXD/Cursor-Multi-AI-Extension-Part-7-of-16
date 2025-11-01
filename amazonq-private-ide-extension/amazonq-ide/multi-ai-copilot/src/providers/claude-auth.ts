import * as vscode from 'vscode';
import axios from 'axios';
import * as puppeteer from 'puppeteer';

interface ClaudeSession {
    sessionKey: string;
    expiresAt: number;
}

export class ClaudeAuth {
    private session: ClaudeSession | null = null;
    private readonly SESSION_KEY = 'claude-session';

    constructor(private context: vscode.ExtensionContext) {
        this.loadSession();
    }

    private loadSession(): void {
        const saved = this.context.globalState.get<ClaudeSession>(this.SESSION_KEY);
        if (saved && saved.expiresAt > Date.now()) {
            this.session = saved;
        }
    }

    private async saveSession(session: ClaudeSession): Promise<void> {
        this.session = session;
        await this.context.globalState.update(this.SESSION_KEY, session);
    }

    public async login(): Promise<boolean> {
        try {
            const browser = await puppeteer.launch({
                headless: false,
                defaultViewport: null,
                args: ['--start-maximized']
            });

            const page = await browser.newPage();
            await page.goto('https://console.anthropic.com/dashboard');

            await vscode.window.showInformationMessage('Login to Claude in the browser', 'OK');

            let sessionKey: string | null = null;

            page.on('response', async (response) => {
                if (response.url().includes('anthropic.com')) {
                    try {
                        const cookies = await page.cookies();
                        const authCookie = cookies.find(c => c.name.includes('session'));
                        if (authCookie) sessionKey = authCookie.value;
                    } catch (e) {}
                }
            });

            await page.waitForNavigation({ waitUntil: 'networkidle2', timeout: 300000 });

            if (!sessionKey) {
                const cookies = await page.cookies();
                const authCookie = cookies.find(c => c.name.includes('session'));
                if (authCookie) sessionKey = authCookie.value;
            }

            await browser.close();

            if (sessionKey) {
                await this.saveSession({
                    sessionKey,
                    expiresAt: Date.now() + (30 * 24 * 60 * 60 * 1000)
                });
                await vscode.window.showInformationMessage('Logged in to Claude!');
                return true;
            }
            return false;
        } catch (error: any) {
            await vscode.window.showErrorMessage(`Login failed: ${error.message}`);
            return false;
        }
    }

    public async sendMessage(prompt: string): Promise<string> {
        if (!this.session || this.session.expiresAt < Date.now()) {
            const success = await this.login();
            if (!success) throw new Error('Login required');
        }

        const response = await axios.post(
            'https://api.anthropic.com/v1/messages',
            {
                model: 'claude-3-5-sonnet-20241022',
                messages: [{ role: 'user', content: prompt }],
                max_tokens: 4096
            },
            { headers: { 'x-api-key': this.session!.sessionKey } }
        );
        return response.data.content[0].text || 'No response';
    }

    public isLoggedIn(): boolean {
        return this.session !== null && this.session.expiresAt > Date.now();
    }

    public async logout(): Promise<void> {
        this.session = null;
        await this.context.globalState.update(this.SESSION_KEY, undefined);
    }
}
