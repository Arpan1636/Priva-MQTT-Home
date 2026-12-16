package com.arpan.priva

import org.eclipse.paho.client.mqttv3.*
import org.json.JSONArray
import org.json.JSONObject
import java.util.concurrent.Executors

class PrivaMqtt(private val js:(String)->Unit) {
    private val worker=Executors.newSingleThreadExecutor()
    @Volatile private var client:MqttClient?=null
    @Volatile private var host=""
    private val lastSeen=LongArray(9)
    private val states=Array(9){IntArray(4){-1}}
    private val online=BooleanArray(9)
    private data class Pending(val id:Int,val wanted:String,val time:Long)
    private val pending=mutableMapOf<String,Pending>()

    private fun finish(id:Int,msg:String)=js("relayResult("+id+","+JSONObject.quote(msg)+")")
    private fun message(topic:String,payload:String){
        val parts=topic.split("/")
        if(parts.size<4||parts[0]!="priva"||parts[1]!="node")return
        val n=parts[2].toIntOrNull()?:return
        if(n !in 1..8)return
        synchronized(this){
            if(parts.size==4&&parts[3]=="availability"){
                online[n]=payload=="online"
                if(online[n])lastSeen[n]=System.currentTimeMillis()
            }
            if(parts.size==4&&parts[3]=="heartbeat"){
                online[n]=true;lastSeen[n]=System.currentTimeMillis()
            }
            if(parts.size==6&&parts[3]=="relay"&&parts[5]=="state"){
                val r=parts[4].toIntOrNull()?:return
                if(r !in 1..4||payload!="ON"&&payload!="OFF")return
                states[n][r-1]=if(payload=="ON")1 else 0
                lastSeen[n]=System.currentTimeMillis();online[n]=true
                val key=n.toString()+":"+r
                val p=pending[key]
                if(p!=null&&p.wanted==payload){
                    pending.remove(key)
                    finish(p.id,"Node "+n+" Relay "+r+": "+payload+" state confirmed")
                }
            }
        }
    }
    private fun connect(target:String){
        if(!target.matches(Regex("^[A-Za-z0-9.-]{1,253}$")))return
        if(client?.isConnected==true&&host==target)return
        try{client?.disconnectForcibly();client?.close()}catch(_:Exception){}
        client=null;host=target
        try{
            val c=MqttClient("tcp://"+target+":1883",MqttClient.generateClientId(),null)
            c.setCallback(object:MqttCallback{
                override fun connectionLost(cause:Throwable?){}
                override fun deliveryComplete(token:IMqttDeliveryToken?){}
                override fun messageArrived(topic:String,msg:MqttMessage){
                    message(topic,String(msg.payload,Charsets.UTF_8))
                }
            })
            val options=MqttConnectOptions()
            options.isCleanSession=true
            options.isAutomaticReconnect=true
            options.connectionTimeout=3
            options.keepAliveInterval=15
            c.connect(options)
            c.subscribe(arrayOf("priva/node/+/availability","priva/node/+/heartbeat",
                "priva/node/+/relay/+/state"))
            client=c
        }catch(_:Exception){client=null}
    }
    fun poll(target:String){
        worker.execute{
            connect(target)
            val ok=client?.isConnected==true
            val nodes=JSONArray()
            synchronized(this){
                val now=System.currentTimeMillis()
                for(n in 1..8){
                    val relays=JSONArray()
                    states[n].forEach{relays.put(it)}
                    nodes.put(JSONObject().put("id",n)
                        .put("online",ok&&online[n]&&lastSeen[n]>0&&now-lastSeen[n]<18000)
                        .put("relays",relays))
                }
                val expired=pending.filterValues{now-it.time>6500}
                expired.forEach{(key,p)->pending.remove(key);finish(p.id,"Relay state confirmation timeout")}
            }
            val obj=JSONObject().put("hub",ok).put("nodes",nodes)
            if(!ok)obj.put("error","MQTT offline. Connect to PRIVA-HOME")
            js("applyHubSnapshot("+JSONObject.quote(obj.toString())+")")
        }
    }
    fun command(target:String,node:Int,relay:Int,on:Boolean,id:Int){
        worker.execute{
            if(node !in 1..8||relay !in 1..4||id<1){finish(id,"Invalid relay");return@execute}
            connect(target)
            val c=client
            if(c?.isConnected!=true){finish(id,"MQTT broker offline");return@execute}
            val key=node.toString()+":"+relay
            synchronized(this){
                if(pending.containsKey(key)){finish(id,"Command pending");return@execute}
                pending[key]=Pending(id,if(on)"ON" else "OFF",System.currentTimeMillis())
            }
            try {
                val msg=MqttMessage((if(on)"ON" else "OFF").toByteArray())
                msg.qos=0;msg.isRetained=false
                c.publish("priva/node/"+node+"/relay/"+relay+"/set",msg)
            }catch(_:Exception){
                synchronized(this){pending.remove(key)}
                finish(id,"MQTT publish failed")
            }
        }
    }
    fun close(){
        worker.execute{try{client?.disconnectForcibly();client?.close()}catch(_:Exception){}}
        worker.shutdown()
    }
}
