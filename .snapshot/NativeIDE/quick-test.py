import requests
import json

try:
    response = requests.post('http://localhost:11434/api/generate', 
        json={"model": "codellama:7b", "prompt": "Hello", "stream": False},
        timeout=10)
    print("✅ Ollama working!")
    print(response.json().get('response', 'No response'))
except Exception as e:
    print(f"❌ Error: {e}")