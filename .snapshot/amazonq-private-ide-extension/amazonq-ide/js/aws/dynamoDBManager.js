class DynamoDBManager {
    constructor() {
        this.tables = [];
        this.currentTable = null;
    }

    async listTables() {
        const response = await fetch('/api/aws/dynamodb/tables');
        const data = await response.json();
        this.tables = data.tables || [];
        return this.tables;
    }

    async describeTable(tableName) {
        const response = await fetch(`/api/aws/dynamodb/describe/${tableName}`);
        return response.json();
    }

    async scan(tableName, limit = 100) {
        const response = await fetch(`/api/aws/dynamodb/scan?table=${tableName}&limit=${limit}`);
        return response.json();
    }

    async query(tableName, keyCondition, filterExpression = null) {
        const response = await fetch('/api/aws/dynamodb/query', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ tableName, keyCondition, filterExpression })
        });
        return response.json();
    }

    async getItem(tableName, key) {
        const response = await fetch('/api/aws/dynamodb/get', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ tableName, key })
        });
        return response.json();
    }

    async putItem(tableName, item) {
        const response = await fetch('/api/aws/dynamodb/put', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ tableName, item })
        });
        return response.json();
    }

    async deleteItem(tableName, key) {
        const response = await fetch('/api/aws/dynamodb/delete', {
            method: 'DELETE',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ tableName, key })
        });
        return response.json();
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = DynamoDBManager;
}
