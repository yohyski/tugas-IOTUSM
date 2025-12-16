<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<title>ESP8266 Monitoring</title>

<script src="https://cdn.jsdelivr.net/npm/chart.js"></script>

<style>
body{
    margin:0;
    font-family:Segoe UI, sans-serif;
    background:linear-gradient(135deg,#020617,#0f172a);
    color:white;
}
.container{
    width:95%;
    max-width:1000px;
    margin:auto;
    padding:20px 0;
}
h2{
    text-align:center;
    margin-bottom:20px;
    letter-spacing:1px;
}
.grid{
    display:grid;
    grid-template-columns:repeat(auto-fit,minmax(220px,1fr));
    gap:15px;
}
.card{
    background:#1e293b;
    border-radius:14px;
    padding:20px;
    box-shadow:0 10px 25px rgba(0,0,0,.3);
}
.label{
    font-size:14px;
    color:#94a3b8;
}
.value{
    font-size:34px;
    margin-top:5px;
    color:#38bdf8;
}
.status{
    font-size:22px;
    font-weight:bold;
    margin-top:10px;
}
.normal{ color:#22c55e }
.warning{ color:#f97316 }

canvas{
    background:#020617;
    border-radius:14px;
    padding:15px;
}
.footer{
    text-align:center;
    font-size:13px;
    color:#64748b;
    margin-top:15px;
}
</style>
</head>

<body>
<div class="container">

<h2>🌡️ ESP8266 Realtime Monitoring</h2>

<!-- CARD ATAS -->
<div class="grid">
    <div class="card">
        <div class="label">Suhu</div>
        <div class="value" id="suhu">-- °C</div>
    </div>

    <div class="card">
        <div class="label">Kelembapan</div>
        <div class="value" id="hum">-- %</div>
    </div>

    <div class="card">
        <div class="label">Waktu</div>
        <div class="value" id="time">--:--:--</div>
    </div>

    <div class="card">
        <div class="label">Status Uap</div>
        <div class="status" id="status">--</div>
    </div>
</div>

<!-- GRAFIK -->
<div class="card" style="margin-top:20px">
    <canvas id="chart" height="120"></canvas>
</div>

<div class="footer">
Realtime ESP8266 • Data update tiap 2 detik
</div>

</div>

<script>
const ctx=document.getElementById("chart");
const chart=new Chart(ctx,{
    type:'line',
    data:{
        labels:[],
        datasets:[
            {
                label:'Suhu (°C)',
                data:[],
                tension:.4,
                borderWidth:2
            },
            {
                label:'Kelembapan (%)',
                data:[],
                tension:.4,
                borderWidth:2
            }
        ]
    },
    options:{
        animation:false,
        plugins:{
            legend:{labels:{color:'white'}}
        },
        scales:{
            x:{ticks:{color:'#cbd5f5'}},
            y:{ticks:{color:'#cbd5f5'}}
        }
    }
});

function loadData(){
    fetch("sensor_latest.php")
    .then(res=>res.json())
    .then(d=>{
        document.getElementById("suhu").innerHTML = d.suhu+" °C";
        document.getElementById("hum").innerHTML  = d.kelembapan+" %";
        document.getElementById("time").innerHTML = d.waktu.split(" ")[1];

        // STATUS UAP
        const status=document.getElementById("status");
        if(d.kelembapan >= 75){
            status.innerHTML="💨 BANYAK UAP";
            status.className="status warning";
        }else{
            status.innerHTML="🙂 NORMAL";
            status.className="status normal";
        }

        chart.data.labels.push(d.waktu.split(" ")[1]);
        chart.data.datasets[0].data.push(d.suhu);
        chart.data.datasets[1].data.push(d.kelembapan);

        if(chart.data.labels.length>25){
            chart.data.labels.shift();
            chart.data.datasets.forEach(ds=>ds.data.shift());
        }
        chart.update();
    });
}

setInterval(loadData,2000);
loadData();
</script>

</body>
</html>
