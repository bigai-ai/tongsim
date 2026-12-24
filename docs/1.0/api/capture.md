---
title: "Capture"
archive_revision: "7d1d98f058e1bfcbd18c3d38ce15f566831c1379"
archive_toc: [{"title": "Capture", "id": "capture", "level": 1, "children": [{"title": "Key Functions", "id": "key-functions", "level": 2, "children": []}, {"title": "API References", "id": "api-references", "level": 2, "children": []}, {"title": "list_cameras", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.list_cameras", "level": 2, "children": []}, {"title": "create_camera", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.create_camera", "level": 2, "children": []}, {"title": "destroy_camera", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.destroy_camera", "level": 2, "children": []}, {"title": "set_camera_pose", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.set_camera_pose", "level": 2, "children": []}, {"title": "update_camera_params", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.update_camera_params", "level": 2, "children": []}, {"title": "attach_camera", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.attach_camera", "level": 2, "children": []}, {"title": "capture_snapshot", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.capture_snapshot", "level": 2, "children": []}, {"title": "get_status", "id": "tongsim.connection.grpc.capture_api.CaptureAPI.get_status", "level": 2, "children": []}]}]
---

<!-- Static API snapshot from 7d1d98f. No Python source is needed to build this page. -->
<div class="doc-archive">
<h1 id="capture"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="M4 4h3l2-2h6l2 2h3a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2m8 3a5 5 0 0 0-5 5 5 5 0 0 0 5 5 5 5 0 0 0 5-5 5 5 0 0 0-5-5m0 2a3 3 0 0 1 3 3 3 3 0 0 1-3 3 3 3 0 0 1-3-3 3 3 0 0 1 3-3"/></svg></span> Capture<a class="headerlink" href="#capture" title="Permanent link">&para;</a></h1>
<p>The <strong>Capture API</strong> provides snapshot-based RGB/Depth capture from Unreal.</p>
<ul>
<li>Protocol: <code>protobuf/tongsim_lite_protobuf/capture.proto</code></li>
<li>SDK wrapper: <code>tongsim.connection.grpc.capture_api.CaptureAPI</code></li>
</ul>
<div class="admonition tip">
<p class="admonition-title"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="M12 21.5c-1.35-.85-3.8-1.5-5.5-1.5-1.65 0-3.35.3-4.75 1.05-.1.05-.15.05-.25.05-.25 0-.5-.25-.5-.5V6c.6-.45 1.25-.75 2-1 1.11-.35 2.33-.5 3.5-.5 1.95 0 4.05.4 5.5 1.5 1.45-1.1 3.55-1.5 5.5-1.5 1.17 0 2.39.15 3.5.5.75.25 1.4.55 2 1v14.6c0 .25-.25.5-.5.5-.1 0-.15 0-.25-.05-1.4-.75-3.1-1.05-4.75-1.05-1.7 0-4.15.65-5.5 1.5M12 8v11.5c1.35-.85 3.8-1.5 5.5-1.5 1.2 0 2.4.15 3.5.5V7c-1.1-.35-2.3-.5-3.5-.5-1.7 0-4.15.65-5.5 1.5m1 3.5c1.11-.68 2.6-1 4.5-1 .91 0 1.76.09 2.5.28V9.23c-.87-.15-1.71-.23-2.5-.23q-2.655 0-4.5.84zm4.5.17c-1.71 0-3.21.26-4.5.79v1.69c1.11-.65 2.6-.99 4.5-.99 1.04 0 1.88.08 2.5.24v-1.5c-.87-.16-1.71-.23-2.5-.23m2.5 2.9c-.87-.16-1.71-.24-2.5-.24-1.83 0-3.33.27-4.5.8v1.69c1.11-.66 2.6-.99 4.5-.99 1.04 0 1.88.08 2.5.24z"/></svg></span> Usage guide</p>
<p>See <a href="../../guides/capture/">TongSim Capture</a> for end-to-end examples and decoding notes.</p>
</div>
<hr />
<h2 id="key-functions">Key Functions<a class="headerlink" href="#key-functions" title="Permanent link">&para;</a></h2>
<ul>
<li><code>list_cameras</code>: List capture cameras created in the current session.</li>
<li><code>create_camera</code>: Spawn a capture camera actor and apply capture parameters.</li>
<li><code>set_camera_pose</code> / <code>attach_camera</code>: Move the camera or attach it to a parent actor.</li>
<li><code>update_camera_params</code>: Update parameters (fails if the camera is capturing).</li>
<li><code>capture_snapshot</code>: Capture a single frame (color/depth optional).</li>
<li><code>get_status</code>: Query capture status.</li>
<li><code>destroy_camera</code>: Cleanup a camera.</li>
</ul>
<hr />
<h2 id="api-references">API References<a class="headerlink" href="#api-references" title="Permanent link">&para;</a></h2>


<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.list_cameras" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.list_cameras</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.list_cameras" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">list_cameras</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n"><span title="typing.Any">Any</span></span><span class="p">]]</span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">78</span>
<span class="normal">79</span>
<span class="normal">80</span>
<span class="normal">81</span>
<span class="normal">82</span>
<span class="normal">83</span>
<span class="normal">84</span>
<span class="normal">85</span>
<span class="normal">86</span>
<span class="normal">87</span>
<span class="normal">88</span>
<span class="normal">89</span>
<span class="normal">90</span>
<span class="normal">91</span>
<span class="normal">92</span>
<span class="normal">93</span>
<span class="normal">94</span>
<span class="normal">95</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">()</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">list_cameras</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">[</span><span class="nb">str</span><span class="p">,</span> <span class="n">Any</span><span class="p">]]:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">resp</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">ListCaptureCameras</span><span class="p">(</span><span class="n">capture_pb2</span><span class="o">.</span><span class="n">ListCaptureCamerasRequest</span><span class="p">())</span>
    <span class="n">out</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">[</span><span class="nb">str</span><span class="p">,</span> <span class="n">Any</span><span class="p">]]</span> <span class="o">=</span> <span class="p">[]</span>
    <span class="k">for</span> <span class="n">desc</span> <span class="ow">in</span> <span class="n">resp</span><span class="o">.</span><span class="n">cameras</span><span class="p">:</span>
        <span class="n">item</span> <span class="o">=</span> <span class="p">{</span>
            <span class="s2">&quot;camera&quot;</span><span class="p">:</span> <span class="p">{</span>
                <span class="s2">&quot;id&quot;</span><span class="p">:</span> <span class="n">desc</span><span class="o">.</span><span class="n">camera</span><span class="o">.</span><span class="n">id</span><span class="o">.</span><span class="n">guid</span><span class="p">,</span>
                <span class="s2">&quot;name&quot;</span><span class="p">:</span> <span class="n">desc</span><span class="o">.</span><span class="n">camera</span><span class="o">.</span><span class="n">name</span><span class="p">,</span>
                <span class="s2">&quot;class_path&quot;</span><span class="p">:</span> <span class="n">desc</span><span class="o">.</span><span class="n">camera</span><span class="o">.</span><span class="n">class_path</span><span class="p">,</span>
            <span class="p">},</span>
            <span class="s2">&quot;params&quot;</span><span class="p">:</span> <span class="n">desc</span><span class="o">.</span><span class="n">params</span><span class="p">,</span>
            <span class="s2">&quot;status&quot;</span><span class="p">:</span> <span class="n">desc</span><span class="o">.</span><span class="n">status</span><span class="p">,</span>
        <span class="p">}</span>
        <span class="n">out</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="n">item</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">out</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.create_camera" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.create_camera</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.create_camera" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">create_camera</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="o">*</span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
    <span class="n">params</span><span class="p">:</span> <span class="n"><span title="dict">dict</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n"><span title="typing.Any">Any</span></span><span class="p">],</span>
    <span class="n">capture_name</span><span class="p">:</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">attach_parent</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">attach_socket</span><span class="p">:</span> <span class="n"><span title="str">str</span></span> <span class="o">=</span> <span class="s2">&quot;&quot;</span><span class="p">,</span>
    <span class="n">keep_world</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal"> 97</span>
<span class="normal"> 98</span>
<span class="normal"> 99</span>
<span class="normal">100</span>
<span class="normal">101</span>
<span class="normal">102</span>
<span class="normal">103</span>
<span class="normal">104</span>
<span class="normal">105</span>
<span class="normal">106</span>
<span class="normal">107</span>
<span class="normal">108</span>
<span class="normal">109</span>
<span class="normal">110</span>
<span class="normal">111</span>
<span class="normal">112</span>
<span class="normal">113</span>
<span class="normal">114</span>
<span class="normal">115</span>
<span class="normal">116</span>
<span class="normal">117</span>
<span class="normal">118</span>
<span class="normal">119</span>
<span class="normal">120</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">create_camera</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="o">*</span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n">Transform</span><span class="p">,</span>
    <span class="n">params</span><span class="p">:</span> <span class="nb">dict</span><span class="p">[</span><span class="nb">str</span><span class="p">,</span> <span class="n">Any</span><span class="p">],</span>
    <span class="n">capture_name</span><span class="p">:</span> <span class="nb">str</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">attach_parent</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">attach_socket</span><span class="p">:</span> <span class="nb">str</span> <span class="o">=</span> <span class="s2">&quot;&quot;</span><span class="p">,</span>
    <span class="n">keep_world</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">CreateCaptureCameraRequest</span><span class="p">()</span>
    <span class="k">if</span> <span class="n">capture_name</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">capture_name</span> <span class="o">=</span> <span class="n">capture_name</span>
    <span class="n">req</span><span class="o">.</span><span class="n">world_transform</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">_transform_to_proto</span><span class="p">(</span><span class="n">transform</span><span class="p">))</span>
    <span class="n">req</span><span class="o">.</span><span class="n">params</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">_dict_to_params</span><span class="p">(</span><span class="n">params</span><span class="p">))</span>
    <span class="k">if</span> <span class="n">attach_parent</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">attach_parent</span><span class="o">.</span><span class="n">guid</span> <span class="o">=</span> <span class="n">attach_parent</span>
    <span class="n">req</span><span class="o">.</span><span class="n">attach_socket</span> <span class="o">=</span> <span class="n">attach_socket</span>
    <span class="n">req</span><span class="o">.</span><span class="n">keep_world</span> <span class="o">=</span> <span class="n">keep_world</span>
    <span class="n">resp</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">CreateCaptureCamera</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">resp</span><span class="o">.</span><span class="n">camera</span><span class="o">.</span><span class="n">id</span><span class="o">.</span><span class="n">guid</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.destroy_camera" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.destroy_camera</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.destroy_camera" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">destroy_camera</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span><span class="p">,</span>
    <span class="n">force_stop</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">122</span>
<span class="normal">123</span>
<span class="normal">124</span>
<span class="normal">125</span>
<span class="normal">126</span>
<span class="normal">127</span>
<span class="normal">128</span>
<span class="normal">129</span>
<span class="normal">130</span>
<span class="normal">131</span>
<span class="normal">132</span>
<span class="normal">133</span>
<span class="normal">134</span>
<span class="normal">135</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">destroy_camera</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="nb">bytes</span><span class="p">,</span>
    <span class="n">force_stop</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">DestroyCaptureCameraRequest</span><span class="p">(</span>
        <span class="n">camera_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">camera_id</span><span class="p">)</span>
    <span class="p">)</span>
    <span class="n">req</span><span class="o">.</span><span class="n">force_stop_capture</span> <span class="o">=</span> <span class="n">force_stop</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">DestroyCaptureCamera</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.set_camera_pose" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.set_camera_pose</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.set_camera_pose" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">set_camera_pose</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">137</span>
<span class="normal">138</span>
<span class="normal">139</span>
<span class="normal">140</span>
<span class="normal">141</span>
<span class="normal">142</span>
<span class="normal">143</span>
<span class="normal">144</span>
<span class="normal">145</span>
<span class="normal">146</span>
<span class="normal">147</span>
<span class="normal">148</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">set_camera_pose</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">camera_id</span><span class="p">:</span> <span class="nb">bytes</span><span class="p">,</span> <span class="n">transform</span><span class="p">:</span> <span class="n">Transform</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">SetCaptureCameraPoseRequest</span><span class="p">(</span>
        <span class="n">camera_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">camera_id</span><span class="p">),</span>
        <span class="n">world_transform</span><span class="o">=</span><span class="n">_transform_to_proto</span><span class="p">(</span><span class="n">transform</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SetCaptureCameraPose</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.update_camera_params" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.update_camera_params</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.update_camera_params" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">update_camera_params</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span><span class="p">,</span>
    <span class="n">params</span><span class="p">:</span> <span class="n"><span title="dict">dict</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n"><span title="typing.Any">Any</span></span><span class="p">],</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">150</span>
<span class="normal">151</span>
<span class="normal">152</span>
<span class="normal">153</span>
<span class="normal">154</span>
<span class="normal">155</span>
<span class="normal">156</span>
<span class="normal">157</span>
<span class="normal">158</span>
<span class="normal">159</span>
<span class="normal">160</span>
<span class="normal">161</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">update_camera_params</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">camera_id</span><span class="p">:</span> <span class="nb">bytes</span><span class="p">,</span> <span class="n">params</span><span class="p">:</span> <span class="nb">dict</span><span class="p">[</span><span class="nb">str</span><span class="p">,</span> <span class="n">Any</span><span class="p">]</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">UpdateCaptureCameraParamsRequest</span><span class="p">(</span>
        <span class="n">camera_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">camera_id</span><span class="p">),</span>
        <span class="n">params</span><span class="o">=</span><span class="n">_dict_to_params</span><span class="p">(</span><span class="n">params</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">UpdateCaptureCameraParams</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.attach_camera" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.attach_camera</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.attach_camera" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">attach_camera</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span><span class="p">,</span>
    <span class="n">parent_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span><span class="p">,</span>
    <span class="n">socket_name</span><span class="p">:</span> <span class="n"><span title="str">str</span></span> <span class="o">=</span> <span class="s2">&quot;&quot;</span><span class="p">,</span>
    <span class="n">keep_world</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">163</span>
<span class="normal">164</span>
<span class="normal">165</span>
<span class="normal">166</span>
<span class="normal">167</span>
<span class="normal">168</span>
<span class="normal">169</span>
<span class="normal">170</span>
<span class="normal">171</span>
<span class="normal">172</span>
<span class="normal">173</span>
<span class="normal">174</span>
<span class="normal">175</span>
<span class="normal">176</span>
<span class="normal">177</span>
<span class="normal">178</span>
<span class="normal">179</span>
<span class="normal">180</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">attach_camera</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="nb">bytes</span><span class="p">,</span>
    <span class="n">parent_id</span><span class="p">:</span> <span class="nb">bytes</span><span class="p">,</span>
    <span class="n">socket_name</span><span class="p">:</span> <span class="nb">str</span> <span class="o">=</span> <span class="s2">&quot;&quot;</span><span class="p">,</span>
    <span class="n">keep_world</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">AttachCaptureCameraRequest</span><span class="p">(</span>
        <span class="n">camera_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">camera_id</span><span class="p">),</span>
        <span class="n">parent_actor_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">parent_id</span><span class="p">),</span>
        <span class="n">socket_name</span><span class="o">=</span><span class="n">socket_name</span><span class="p">,</span>
        <span class="n">keep_world</span><span class="o">=</span><span class="n">keep_world</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">AttachCaptureCamera</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.capture_snapshot" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.capture_snapshot</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.capture_snapshot" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">capture_snapshot</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span><span class="p">,</span>
    <span class="o">*</span><span class="p">,</span>
    <span class="n">include_color</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">include_depth</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">timeout_seconds</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">0.5</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n"><span title="typing.Any">Any</span></span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">182</span>
<span class="normal">183</span>
<span class="normal">184</span>
<span class="normal">185</span>
<span class="normal">186</span>
<span class="normal">187</span>
<span class="normal">188</span>
<span class="normal">189</span>
<span class="normal">190</span>
<span class="normal">191</span>
<span class="normal">192</span>
<span class="normal">193</span>
<span class="normal">194</span>
<span class="normal">195</span>
<span class="normal">196</span>
<span class="normal">197</span>
<span class="normal">198</span>
<span class="normal">199</span>
<span class="normal">200</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">capture_snapshot</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">camera_id</span><span class="p">:</span> <span class="nb">bytes</span><span class="p">,</span>
    <span class="o">*</span><span class="p">,</span>
    <span class="n">include_color</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">include_depth</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">timeout_seconds</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">0.5</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span><span class="p">[</span><span class="nb">str</span><span class="p">,</span> <span class="n">Any</span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">CaptureSnapshotRequest</span><span class="p">(</span>
        <span class="n">camera_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">camera_id</span><span class="p">),</span>
        <span class="n">include_color</span><span class="o">=</span><span class="n">include_color</span><span class="p">,</span>
        <span class="n">include_depth</span><span class="o">=</span><span class="n">include_depth</span><span class="p">,</span>
        <span class="n">timeout_seconds</span><span class="o">=</span><span class="n">timeout_seconds</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="n">resp</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">CaptureSnapshot</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">_frame_to_dict</span><span class="p">(</span><span class="n">resp</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.capture_api.CaptureAPI.get_status" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.capture_api.CaptureAPI.get_status</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.capture_api.CaptureAPI.get_status" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">get_status</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">camera_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n"><span title="typing.Any">Any</span></span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\capture_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">202</span>
<span class="normal">203</span>
<span class="normal">204</span>
<span class="normal">205</span>
<span class="normal">206</span>
<span class="normal">207</span>
<span class="normal">208</span>
<span class="normal">209</span>
<span class="normal">210</span>
<span class="normal">211</span>
<span class="normal">212</span>
<span class="normal">213</span>
<span class="normal">214</span>
<span class="normal">215</span>
<span class="normal">216</span>
<span class="normal">217</span>
<span class="normal">218</span>
<span class="normal">219</span>
<span class="normal">220</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">get_status</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">camera_id</span><span class="p">:</span> <span class="nb">bytes</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span><span class="p">[</span><span class="nb">str</span><span class="p">,</span> <span class="n">Any</span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">capture_pb2_grpc</span><span class="o">.</span><span class="n">CaptureServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">capture_pb2</span><span class="o">.</span><span class="n">GetCaptureStatusRequest</span><span class="p">(</span>
        <span class="n">camera_id</span><span class="o">=</span><span class="n">object_pb2</span><span class="o">.</span><span class="n">ObjectId</span><span class="p">(</span><span class="n">guid</span><span class="o">=</span><span class="n">camera_id</span><span class="p">)</span>
    <span class="p">)</span>
    <span class="n">resp</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">GetCaptureStatus</span><span class="p">(</span><span class="n">req</span><span class="p">)</span>
    <span class="k">return</span> <span class="p">{</span>
        <span class="s2">&quot;capturing&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">capturing</span><span class="p">,</span>
        <span class="s2">&quot;queue_count&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">queue_count</span><span class="p">,</span>
        <span class="s2">&quot;compressed_queue_count&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">compressed_queue_count</span><span class="p">,</span>
        <span class="s2">&quot;width&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">width</span><span class="p">,</span>
        <span class="s2">&quot;height&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">height</span><span class="p">,</span>
        <span class="s2">&quot;fov_degrees&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">fov_degrees</span><span class="p">,</span>
        <span class="s2">&quot;depth_mode&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">status</span><span class="o">.</span><span class="n">depth_mode</span><span class="p">,</span>
    <span class="p">}</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>
</div>
