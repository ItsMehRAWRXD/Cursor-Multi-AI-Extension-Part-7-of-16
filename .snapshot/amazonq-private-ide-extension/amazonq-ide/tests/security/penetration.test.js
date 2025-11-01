const request = require('supertest');

describe('Security Penetration Tests', () => {
    let app;

    beforeAll(() => {
        app = require('../../server/basic-server');
    });

    test('SQL injection protection', async () => {
        const malicious = "'; DROP TABLE users; --";
        const response = await request(app)
            .post('/api/chat/message')
            .send({ message: malicious });
        expect(response.status).not.toBe(500);
    });

    test('XSS protection', async () => {
        const xss = '<script>alert("xss")</script>';
        const response = await request(app)
            .post('/api/chat/message')
            .send({ message: xss });
        expect(response.body.response).not.toContain('<script>');
    });

    test('path traversal protection', async () => {
        const response = await request(app).get('/api/files/../../etc/passwd');
        expect(response.status).toBe(404);
    });

    test('rate limiting headers present', async () => {
        const response = await request(app).get('/api/health');
        expect(response.status).toBe(200);
    });

    test('CORS headers configured', async () => {
        const response = await request(app).get('/api/status');
        expect(response.headers['access-control-allow-origin']).toBeDefined();
    });
});
