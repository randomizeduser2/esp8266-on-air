from fastapi import FastAPI, Request
import uvicorn
from datetime import datetime

app = FastAPI()

@app.get("/")
async def root():
    return {"message": "ESP8266 Server Running", "time": datetime.now().isoformat()}

@app.get("/esp8266")
async def esp8266_get(request: Request):
    client_ip = request.client.host
    query_params = dict(request.query_params)

    print(f"\n{'='*50}")
    print(f"[{datetime.now().strftime('%H:%M:%S')}] GET Request from ESP8266")
    print(f"{'='*50}")
    print(f"Client IP: {client_ip}")
    print(f"Query Params: {query_params}")
    print(f"{'='*50}\n")

    return {
        "status": "success",
        "message": "Data received",
        "timestamp": datetime.now().isoformat(),
        "data": query_params
    }

@app.post("/esp8266")
async def esp8266_post(request: Request):
    client_ip = request.client.host

    try:
        body = await request.json()
    except:
        body = await request.body()
        body = body.decode('utf-8') if body else "No body"

    print(f"\n{'='*50}")
    print(f"[{datetime.now().strftime('%H:%M:%S')}] POST Request from ESP8266")
    print(f"{'='*50}")
    print(f"Client IP: {client_ip}")
    print(f"Body: {body}")
    print(f"{'='*50}\n")

    return {
        "status": "success",
        "message": "Data received",
        "timestamp": datetime.now().isoformat(),
        "received_data": body
    }

if __name__ == "__main__":
    print("Starting FastAPI server on http://localhost:8000")
    print("ESP8266 endpoint: http://localhost:8000/esp8266")
    uvicorn.run(app, host="0.0.0.0", port=8000)