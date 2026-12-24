---
title: "Core Control"
archive_revision: "7d1d98f058e1bfcbd18c3d38ce15f566831c1379"
archive_toc: [{"title": "Core Control", "id": "core-control", "level": 1, "children": [{"title": "Key Functions", "id": "key-functions", "level": 2, "children": []}, {"title": "API References", "id": "api-references", "level": 2, "children": []}, {"title": "query_info", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.query_info", "level": 2, "children": []}, {"title": "reset_level", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.reset_level", "level": 2, "children": []}, {"title": "get_actor_state", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_state", "level": 2, "children": []}, {"title": "get_actor_transform", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_transform", "level": 2, "children": []}, {"title": "set_actor_transform", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_transform", "level": 2, "children": []}, {"title": "spawn_actor", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor", "level": 2, "children": []}, {"title": "destroy_actor", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.destroy_actor", "level": 2, "children": []}, {"title": "simple_move_towards", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.simple_move_towards", "level": 2, "children": []}, {"title": "query_navigation_path", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.query_navigation_path", "level": 2, "children": []}, {"title": "navigate_to_location", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.navigate_to_location", "level": 2, "children": []}, {"title": "pick_up_object", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.pick_up_object", "level": 2, "children": []}, {"title": "drop_object", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.drop_object", "level": 2, "children": []}, {"title": "exec_console_command", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.exec_console_command", "level": 2, "children": []}, {"title": "single_line_trace_by_object", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.single_line_trace_by_object", "level": 2, "children": []}, {"title": "multi_line_trace_by_object", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.multi_line_trace_by_object", "level": 2, "children": []}]}]
---

<!-- Static API snapshot from 7d1d98f. No Python source is needed to build this page. -->
<div class="doc-archive">
<h1 id="core-control">Core Control<a class="headerlink" href="#core-control" title="Permanent link">&para;</a></h1>
<p>This page documents TongSIM Lite’s <strong>baseline control API</strong> for interacting with
gameplay actors: querying state, spawning/destroying actors, navigation helpers,
physics traces, and UE console commands.</p>
<div class="admonition note">
<p class="admonition-title"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="M11 9h2V7h-2m1 13c-4.41 0-8-3.59-8-8s3.59-8 8-8 8 3.59 8 8-3.59 8-8 8m0-18A10 10 0 0 0 2 12a10 10 0 0 0 10 10 10 10 0 0 0 10-10A10 10 0 0 0 12 2m-1 15h2v-6h-2z"/></svg></span> Naming note</p>
<p>In the protocol, these methods are implemented by <code>DemoRLService</code> (see
<code>protobuf/tongsim_lite_protobuf/demo_rl.proto</code>). Despite the proto name,
the API is used as the <strong>general-purpose</strong> control surface in TongSIM Lite.</p>
</div>
<h2 id="key-functions">Key Functions<a class="headerlink" href="#key-functions" title="Permanent link">&para;</a></h2>
<ul>
<li><code>query_info</code>: Fetch aggregated actor snapshots, including every tracked actor.</li>
<li><code>reset_level</code>: Reload the current level to its initial state (map travel).</li>
<li><code>get_actor_state</code>: Retrieve an actor's position, orientation vectors, and tag
  metadata by GUID.</li>
<li><code>get_actor_transform</code> / <code>set_actor_transform</code>: Read or update an actor's
  world transform.</li>
<li><code>spawn_actor</code> / <code>destroy_actor</code>: Create or remove actors in the current world.</li>
<li><code>simple_move_towards</code>: Move an actor toward a world target with a constant
  speed helper.</li>
<li><code>query_navigation_path</code>: Ask the UE navigation system for a path between two
  world locations.</li>
<li><code>navigate_to_location</code>: Move a character using UE NavMesh navigation.</li>
<li><code>pick_up_object</code> / <code>drop_object</code>: Task-oriented interaction helpers (level
  support required).</li>
<li><code>exec_console_command</code>: Execute arbitrary UE console commands on the server.</li>
<li><code>single_line_trace_by_object</code> / <code>multi_line_trace_by_object</code>: Perform physics
  traces and gather hit information.</li>
</ul>
<h2 id="api-references">API References<a class="headerlink" href="#api-references" title="Permanent link">&para;</a></h2>


<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.query_info" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.query_info</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.query_info" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">query_info</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">]</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Fetch state snapshots for every actor in the current Demo RL scene.</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><span title="list">list</span>[<span title="dict">dict</span>]</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>list[dict]: One entry per actor with GUID, name, class path,
location vectors, basis vectors, bounding box and tag metadata.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">166</span>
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
<span class="normal">180</span>
<span class="normal">181</span>
<span class="normal">182</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">[])</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">query_info</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Fetch state snapshots for every actor in the current Demo RL scene.</span>

<span class="sd">    Returns:</span>
<span class="sd">        list[dict]: One entry per actor with GUID, name, class path,</span>
<span class="sd">            location vectors, basis vectors, bounding box and tag metadata.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">DemoRLState</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">QueryState</span><span class="p">(</span><span class="n">Empty</span><span class="p">(),</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>

    <span class="n">result</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]</span> <span class="o">=</span> <span class="p">[]</span>
    <span class="k">for</span> <span class="n">actor</span> <span class="ow">in</span> <span class="n">resp</span><span class="o">.</span><span class="n">actor_states</span><span class="p">:</span>
        <span class="n">result</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="n">_actor_state_to_dict</span><span class="p">(</span><span class="n">actor</span><span class="p">))</span>
    <span class="k">return</span> <span class="n">result</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.reset_level" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.reset_level</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.reset_level" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">reset_level</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">60.0</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Reset the active Demo RL level.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">184</span>
<span class="normal">185</span>
<span class="normal">186</span>
<span class="normal">187</span>
<span class="normal">188</span>
<span class="normal">189</span>
<span class="normal">190</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">reset_level</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">60.0</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;Reset the active Demo RL level.&quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">ResetLevel</span><span class="p">(</span><span class="n">Empty</span><span class="p">(),</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_state" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_state</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_state" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">get_actor_state</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Fetch the state of a single actor by identifier.</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><span title="dict">dict</span> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>dict | None: Actor metadata dictionary, or <code>None</code> on failure.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">246</span>
<span class="normal">247</span>
<span class="normal">248</span>
<span class="normal">249</span>
<span class="normal">250</span>
<span class="normal">251</span>
<span class="normal">252</span>
<span class="normal">253</span>
<span class="normal">254</span>
<span class="normal">255</span>
<span class="normal">256</span>
<span class="normal">257</span>
<span class="normal">258</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">get_actor_state</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Fetch the state of a single actor by identifier.</span>

<span class="sd">    Returns:</span>
<span class="sd">        dict | None: Actor metadata dictionary, or ``None`` on failure.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">GetActorStateRequest</span><span class="p">(</span><span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">))</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">GetActorStateResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">GetActorState</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">_actor_state_to_dict</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">actor_state</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_transform" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_transform</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_transform" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">get_actor_transform</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Retrieve an actor's world transform.</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Transform | None: World transform, or <code>None</code> on failure.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">260</span>
<span class="normal">261</span>
<span class="normal">262</span>
<span class="normal">263</span>
<span class="normal">264</span>
<span class="normal">265</span>
<span class="normal">266</span>
<span class="normal">267</span>
<span class="normal">268</span>
<span class="normal">269</span>
<span class="normal">270</span>
<span class="normal">271</span>
<span class="normal">272</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">get_actor_transform</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Transform</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Retrieve an actor&#39;s world transform.</span>

<span class="sd">    Returns:</span>
<span class="sd">        Transform | None: World transform, or ``None`` on failure.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">GetActorTransformRequest</span><span class="p">(</span><span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">))</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">GetActorTransformResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">GetActorTransform</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">transform</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_transform" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_transform</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_transform" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">set_actor_transform</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Teleport an actor to the supplied world transform (TeleportPhysics).</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>bool</code></td>            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>True on success.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">274</span>
<span class="normal">275</span>
<span class="normal">276</span>
<span class="normal">277</span>
<span class="normal">278</span>
<span class="normal">279</span>
<span class="normal">280</span>
<span class="normal">281</span>
<span class="normal">282</span>
<span class="normal">283</span>
<span class="normal">284</span>
<span class="normal">285</span>
<span class="normal">286</span>
<span class="normal">287</span>
<span class="normal">288</span>
<span class="normal">289</span>
<span class="normal">290</span>
<span class="normal">291</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">set_actor_transform</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">,</span> <span class="n">transform</span><span class="p">:</span> <span class="n">Transform</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Teleport an actor to the supplied world transform (TeleportPhysics).</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">SetActorTransformRequest</span><span class="p">(</span>
        <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
        <span class="n">transform</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">transform</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SetActorTransform</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">spawn_actor</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">blueprint</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
    <span class="n">name</span><span class="p">:</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">tags</span><span class="p">:</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Spawn an actor in the Demo RL scene and return its identity information.</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><span title="dict">dict</span> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>dict | None: Dictionary with <code>id</code>, <code>name</code> and <code>class_path</code>.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">293</span>
<span class="normal">294</span>
<span class="normal">295</span>
<span class="normal">296</span>
<span class="normal">297</span>
<span class="normal">298</span>
<span class="normal">299</span>
<span class="normal">300</span>
<span class="normal">301</span>
<span class="normal">302</span>
<span class="normal">303</span>
<span class="normal">304</span>
<span class="normal">305</span>
<span class="normal">306</span>
<span class="normal">307</span>
<span class="normal">308</span>
<span class="normal">309</span>
<span class="normal">310</span>
<span class="normal">311</span>
<span class="normal">312</span>
<span class="normal">313</span>
<span class="normal">314</span>
<span class="normal">315</span>
<span class="normal">316</span>
<span class="normal">317</span>
<span class="normal">318</span>
<span class="normal">319</span>
<span class="normal">320</span>
<span class="normal">321</span>
<span class="normal">322</span>
<span class="normal">323</span>
<span class="normal">324</span>
<span class="normal">325</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">spawn_actor</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">blueprint</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n">Transform</span><span class="p">,</span>
    <span class="n">name</span><span class="p">:</span> <span class="nb">str</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">tags</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">str</span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Spawn an actor in the Demo RL scene and return its identity information.</span>

<span class="sd">    Returns:</span>
<span class="sd">        dict | None: Dictionary with ``id``, ``name`` and ``class_path``.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">SpawnActorRequest</span><span class="p">(</span>
        <span class="n">blueprint</span><span class="o">=</span><span class="n">blueprint</span><span class="p">,</span>
        <span class="n">transform</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">transform</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="k">if</span> <span class="n">name</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">name</span> <span class="o">=</span> <span class="n">name</span>
    <span class="k">if</span> <span class="n">tags</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">tags</span><span class="o">.</span><span class="n">extend</span><span class="p">(</span><span class="n">tags</span><span class="p">)</span>

    <span class="n">resp</span><span class="p">:</span> <span class="n">SpawnActorResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SpawnActor</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span><span class="p">)</span>
    <span class="n">ai</span> <span class="o">=</span> <span class="n">resp</span><span class="o">.</span><span class="n">actor</span>
    <span class="k">return</span> <span class="p">{</span>
        <span class="s2">&quot;id&quot;</span><span class="p">:</span> <span class="n">_fguid_bytes_to_str</span><span class="p">(</span><span class="n">ai</span><span class="o">.</span><span class="n">id</span><span class="o">.</span><span class="n">guid</span><span class="p">),</span>
        <span class="s2">&quot;name&quot;</span><span class="p">:</span> <span class="n">ai</span><span class="o">.</span><span class="n">name</span><span class="p">,</span>
        <span class="s2">&quot;class_path&quot;</span><span class="p">:</span> <span class="n">ai</span><span class="o">.</span><span class="n">class_path</span><span class="p">,</span>
    <span class="p">}</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.destroy_actor" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.destroy_actor</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.destroy_actor" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">destroy_actor</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Destroy an actor in the Demo RL scene.</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>bool</code></td>            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>True on success.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">744</span>
<span class="normal">745</span>
<span class="normal">746</span>
<span class="normal">747</span>
<span class="normal">748</span>
<span class="normal">749</span>
<span class="normal">750</span>
<span class="normal">751</span>
<span class="normal">752</span>
<span class="normal">753</span>
<span class="normal">754</span>
<span class="normal">755</span>
<span class="normal">756</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">destroy_actor</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Destroy an actor in the Demo RL scene.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">DestroyActorRequest</span><span class="p">(</span><span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">))</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">DestroyActor</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.simple_move_towards" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.simple_move_towards</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.simple_move_towards" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">simple_move_towards</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">target_location</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span><span class="p">,</span>
    <span class="n">orientation_mode</span><span class="p">:</span> <span class="n"><span title="tongsim.type.rl_demo.RLDemoOrientationMode">RLDemoOrientationMode</span></span> <span class="o">=</span> <span class="n"><span title="tongsim.type.rl_demo.RLDemoOrientationMode.ORIENTATION_KEEP_CURRENT">ORIENTATION_KEEP_CURRENT</span></span><span class="p">,</span>
    <span class="n">given_forward</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">3600.0</span><span class="p">,</span>
    <span class="n">speed_uu_per_sec</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">300.0</span><span class="p">,</span>
    <span class="n">tolerance_uu</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="tuple">tuple</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span><span class="p">,</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span><span class="p">]</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Move an actor toward the given world-space target using the simple mover.</p>


<p><span class="doc-section-title">Parameters:</span></p>
    <table>
      <thead>
        <tr>
          <th>Name</th>
          <th>Type</th>
          <th>Description</th>
          <th>Default</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                <code>target_location</code>
            </td>
            <td>
                  <code><span title="tongsim.math.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Destination in world coordinates.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>actor_id</code>
            </td>
            <td>
                  <code><span title="bytes">bytes</span> | <span title="str">str</span> | <span title="dict">dict</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Actor identifier (FGuid bytes or GUID string).</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>orientation_mode</code>
            </td>
            <td>
                  <code><span title="tongsim.type.rl_demo.RLDemoOrientationMode">RLDemoOrientationMode</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Orientation strategy applied during movement.</p>
              </div>
            </td>
            <td>
                  <code><span title="tongsim.type.rl_demo.RLDemoOrientationMode.ORIENTATION_KEEP_CURRENT">ORIENTATION_KEEP_CURRENT</span></code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>given_forward</code>
            </td>
            <td>
                  <code><span title="tongsim.math.Vector3">Vector3</span> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Forward vector used when orientation_mode is ORIENTATION_GIVEN.</p>
              </div>
            </td>
            <td>
                  <code>None</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>timeout</code>
            </td>
            <td>
                  <code><span title="float">float</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>RPC timeout in seconds.</p>
              </div>
            </td>
            <td>
                  <code>3600.0</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>speed_uu_per_sec</code>
            </td>
            <td>
                  <code><span title="float">float</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Movement speed in Unreal units per second.</p>
              </div>
            </td>
            <td>
                  <code>300.0</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>tolerance_uu</code>
            </td>
            <td>
                  <code><span title="float">float</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Distance threshold treated as arrival.</p>
              </div>
            </td>
            <td>
                  <code>5.0</code>
            </td>
          </tr>
      </tbody>
    </table>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><span title="tuple">tuple</span>[<span title="dict">dict</span> | None, <span title="dict">dict</span> | None]</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>tuple[Vector3 | None, dict | None]: Current location and optional hit metadata with <code>hit_actor</code> when blocked.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">192</span>
<span class="normal">193</span>
<span class="normal">194</span>
<span class="normal">195</span>
<span class="normal">196</span>
<span class="normal">197</span>
<span class="normal">198</span>
<span class="normal">199</span>
<span class="normal">200</span>
<span class="normal">201</span>
<span class="normal">202</span>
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
<span class="normal">220</span>
<span class="normal">221</span>
<span class="normal">222</span>
<span class="normal">223</span>
<span class="normal">224</span>
<span class="normal">225</span>
<span class="normal">226</span>
<span class="normal">227</span>
<span class="normal">228</span>
<span class="normal">229</span>
<span class="normal">230</span>
<span class="normal">231</span>
<span class="normal">232</span>
<span class="normal">233</span>
<span class="normal">234</span>
<span class="normal">235</span>
<span class="normal">236</span>
<span class="normal">237</span>
<span class="normal">238</span>
<span class="normal">239</span>
<span class="normal">240</span>
<span class="normal">241</span>
<span class="normal">242</span>
<span class="normal">243</span>
<span class="normal">244</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">(</span><span class="kc">None</span><span class="p">,</span> <span class="kc">None</span><span class="p">))</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">simple_move_towards</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">target_location</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">,</span>
    <span class="n">orientation_mode</span><span class="p">:</span> <span class="n">RLDemoOrientationMode</span> <span class="o">=</span> <span class="n">RLDemoOrientationMode</span><span class="o">.</span><span class="n">ORIENTATION_KEEP_CURRENT</span><span class="p">,</span>
    <span class="n">given_forward</span><span class="p">:</span> <span class="n">Vector3</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">3600.0</span><span class="p">,</span>
    <span class="n">speed_uu_per_sec</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">300.0</span><span class="p">,</span>
    <span class="n">tolerance_uu</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">tuple</span><span class="p">[</span><span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">,</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">]:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Move an actor toward the given world-space target using the simple mover.</span>

<span class="sd">    Args:</span>
<span class="sd">        target_location (Vector3): Destination in world coordinates.</span>
<span class="sd">        actor_id (bytes | str | dict): Actor identifier (FGuid bytes or GUID string).</span>
<span class="sd">        orientation_mode (RLDemoOrientationMode): Orientation strategy applied during movement.</span>
<span class="sd">        given_forward (Vector3 | None): Forward vector used when orientation_mode is ORIENTATION_GIVEN.</span>
<span class="sd">        timeout (float): RPC timeout in seconds.</span>
<span class="sd">        speed_uu_per_sec (float): Movement speed in Unreal units per second.</span>
<span class="sd">        tolerance_uu (float): Distance threshold treated as arrival.</span>

<span class="sd">    Returns:</span>
<span class="sd">        tuple[Vector3 | None, dict | None]: Current location and optional hit metadata with ``hit_actor`` when blocked.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">SimpleMoveTowardsRequest</span><span class="p">(</span>
        <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
        <span class="n">target_location</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">target_location</span><span class="p">),</span>
        <span class="n">orientation_mode</span><span class="o">=</span><span class="n">orientation_mode</span><span class="p">,</span>
        <span class="n">speed_uu_per_sec</span><span class="o">=</span><span class="nb">float</span><span class="p">(</span><span class="n">speed_uu_per_sec</span><span class="p">),</span>
        <span class="n">tolerance_uu</span><span class="o">=</span><span class="nb">float</span><span class="p">(</span><span class="n">tolerance_uu</span><span class="p">),</span>
    <span class="p">)</span>

    <span class="k">if</span> <span class="p">(</span>
        <span class="n">orientation_mode</span> <span class="o">==</span> <span class="n">RLDemoOrientationMode</span><span class="o">.</span><span class="n">ORIENTATION_GIVEN</span>
        <span class="ow">and</span> <span class="n">given_forward</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span>
    <span class="p">):</span>
        <span class="n">req</span><span class="o">.</span><span class="n">given_orientation</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">given_forward</span><span class="p">))</span>

    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">SimpleMoveTowardsResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SimpleMoveTowards</span><span class="p">(</span>
        <span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span>
    <span class="p">)</span>

    <span class="n">current_location</span> <span class="o">=</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">current_location</span><span class="p">)</span>

    <span class="n">hit_result</span> <span class="o">=</span> <span class="kc">None</span>
    <span class="k">if</span> <span class="n">resp</span><span class="o">.</span><span class="n">HasField</span><span class="p">(</span><span class="s2">&quot;hit_result&quot;</span><span class="p">):</span>
        <span class="n">hit_result</span> <span class="o">=</span> <span class="p">{</span><span class="s2">&quot;hit_actor&quot;</span><span class="p">:</span> <span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">hit_result</span><span class="o">.</span><span class="n">hit_actor</span><span class="p">)}</span>

    <span class="k">return</span> <span class="n">current_location</span><span class="p">,</span> <span class="n">hit_result</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.query_navigation_path" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.query_navigation_path</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.query_navigation_path" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">query_navigation_path</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">start</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">end</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">allow_partial</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">require_navigable_end_location</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">False</span><span class="p">,</span>
    <span class="n">cost_limit</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">2.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Compute a navigation path between two world positions using the UE navigation system.</p>


<p><span class="doc-section-title">Parameters:</span></p>
    <table>
      <thead>
        <tr>
          <th>Name</th>
          <th>Type</th>
          <th>Description</th>
          <th>Default</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                <code>start</code>
            </td>
            <td>
                  <code><span title="tongsim.math.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Starting world location.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>end</code>
            </td>
            <td>
                  <code><span title="tongsim.math.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Target world location.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>allow_partial</code>
            </td>
            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Allow returning partial paths when a full path is unavailable.</p>
              </div>
            </td>
            <td>
                  <code>True</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>require_navigable_end_location</code>
            </td>
            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Enforce the end point to lie on the navmesh.</p>
              </div>
            </td>
            <td>
                  <code>False</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>cost_limit</code>
            </td>
            <td>
                  <code><span title="float">float</span> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Optional cost threshold; values &lt;= 0 disable it.</p>
              </div>
            </td>
            <td>
                  <code>None</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>timeout</code>
            </td>
            <td>
                  <code><span title="float">float</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>RPC timeout in seconds.</p>
              </div>
            </td>
            <td>
                  <code>2.0</code>
            </td>
          </tr>
      </tbody>
    </table>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>dict</code></td>            <td>
                  <code><span title="dict">dict</span> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Path data including <code>points</code> (list[Vector3]), <code>is_partial</code> (bool), <code>path_cost</code> (float) and <code>path_length</code> (float).</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">390</span>
<span class="normal">391</span>
<span class="normal">392</span>
<span class="normal">393</span>
<span class="normal">394</span>
<span class="normal">395</span>
<span class="normal">396</span>
<span class="normal">397</span>
<span class="normal">398</span>
<span class="normal">399</span>
<span class="normal">400</span>
<span class="normal">401</span>
<span class="normal">402</span>
<span class="normal">403</span>
<span class="normal">404</span>
<span class="normal">405</span>
<span class="normal">406</span>
<span class="normal">407</span>
<span class="normal">408</span>
<span class="normal">409</span>
<span class="normal">410</span>
<span class="normal">411</span>
<span class="normal">412</span>
<span class="normal">413</span>
<span class="normal">414</span>
<span class="normal">415</span>
<span class="normal">416</span>
<span class="normal">417</span>
<span class="normal">418</span>
<span class="normal">419</span>
<span class="normal">420</span>
<span class="normal">421</span>
<span class="normal">422</span>
<span class="normal">423</span>
<span class="normal">424</span>
<span class="normal">425</span>
<span class="normal">426</span>
<span class="normal">427</span>
<span class="normal">428</span>
<span class="normal">429</span>
<span class="normal">430</span>
<span class="normal">431</span>
<span class="normal">432</span>
<span class="normal">433</span>
<span class="normal">434</span>
<span class="normal">435</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">query_navigation_path</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">start</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">end</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">allow_partial</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">require_navigable_end_location</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">False</span><span class="p">,</span>
    <span class="n">cost_limit</span><span class="p">:</span> <span class="nb">float</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">2.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Compute a navigation path between two world positions using the UE navigation system.</span>

<span class="sd">    Args:</span>
<span class="sd">        start (Vector3): Starting world location.</span>
<span class="sd">        end (Vector3): Target world location.</span>
<span class="sd">        allow_partial (bool): Allow returning partial paths when a full path is unavailable.</span>
<span class="sd">        require_navigable_end_location (bool): Enforce the end point to lie on the navmesh.</span>
<span class="sd">        cost_limit (float | None): Optional cost threshold; values &lt;= 0 disable it.</span>
<span class="sd">        timeout (float): RPC timeout in seconds.</span>

<span class="sd">    Returns:</span>
<span class="sd">        dict: Path data including ``points`` (list[Vector3]), ``is_partial`` (bool), ``path_cost`` (float) and ``path_length`` (float).</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">QueryNavigationPathRequest</span><span class="p">(</span>
        <span class="n">start</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">start</span><span class="p">),</span>
        <span class="n">end</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">end</span><span class="p">),</span>
        <span class="n">allow_partial</span><span class="o">=</span><span class="n">allow_partial</span><span class="p">,</span>
        <span class="n">require_navigable_end_location</span><span class="o">=</span><span class="n">require_navigable_end_location</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">if</span> <span class="n">cost_limit</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span> <span class="ow">and</span> <span class="n">cost_limit</span> <span class="o">&gt;</span> <span class="mi">0</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">cost_limit</span> <span class="o">=</span> <span class="nb">float</span><span class="p">(</span><span class="n">cost_limit</span><span class="p">)</span>

    <span class="n">resp</span><span class="p">:</span> <span class="n">QueryNavigationPathResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">QueryNavigationPath</span><span class="p">(</span>
        <span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="p">{</span>
        <span class="s2">&quot;points&quot;</span><span class="p">:</span> <span class="p">[</span><span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">p</span><span class="p">)</span> <span class="k">for</span> <span class="n">p</span> <span class="ow">in</span> <span class="n">resp</span><span class="o">.</span><span class="n">path_points</span><span class="p">],</span>
        <span class="s2">&quot;is_partial&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">is_partial</span><span class="p">),</span>
        <span class="s2">&quot;path_cost&quot;</span><span class="p">:</span> <span class="nb">float</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">path_cost</span><span class="p">)</span> <span class="k">if</span> <span class="nb">hasattr</span><span class="p">(</span><span class="n">resp</span><span class="p">,</span> <span class="s2">&quot;path_cost&quot;</span><span class="p">)</span> <span class="k">else</span> <span class="mf">0.0</span><span class="p">,</span>
        <span class="s2">&quot;path_length&quot;</span><span class="p">:</span> <span class="nb">float</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">path_length</span><span class="p">)</span>
        <span class="k">if</span> <span class="nb">hasattr</span><span class="p">(</span><span class="n">resp</span><span class="p">,</span> <span class="s2">&quot;path_length&quot;</span><span class="p">)</span>
        <span class="k">else</span> <span class="mf">0.0</span><span class="p">,</span>
    <span class="p">}</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.navigate_to_location" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.navigate_to_location</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.navigate_to_location" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">navigate_to_location</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span><span class="p">,</span>
    <span class="n">target_location</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">accept_radius</span><span class="p">:</span> <span class="n"><span title="float">float</span></span><span class="p">,</span>
    <span class="n">allow_partial</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">speed_uu_per_sec</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">3600.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Navigate a Character to a location using UE NavMesh (server-side async Reactor).</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>dict</code></td>            <td>
                  <code><span title="dict">dict</span> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p><code>success</code>, <code>message</code>, <code>final_location</code> and <code>is_partial</code>.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">437</span>
<span class="normal">438</span>
<span class="normal">439</span>
<span class="normal">440</span>
<span class="normal">441</span>
<span class="normal">442</span>
<span class="normal">443</span>
<span class="normal">444</span>
<span class="normal">445</span>
<span class="normal">446</span>
<span class="normal">447</span>
<span class="normal">448</span>
<span class="normal">449</span>
<span class="normal">450</span>
<span class="normal">451</span>
<span class="normal">452</span>
<span class="normal">453</span>
<span class="normal">454</span>
<span class="normal">455</span>
<span class="normal">456</span>
<span class="normal">457</span>
<span class="normal">458</span>
<span class="normal">459</span>
<span class="normal">460</span>
<span class="normal">461</span>
<span class="normal">462</span>
<span class="normal">463</span>
<span class="normal">464</span>
<span class="normal">465</span>
<span class="normal">466</span>
<span class="normal">467</span>
<span class="normal">468</span>
<span class="normal">469</span>
<span class="normal">470</span>
<span class="normal">471</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">navigate_to_location</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">,</span>
    <span class="n">target_location</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">accept_radius</span><span class="p">:</span> <span class="nb">float</span><span class="p">,</span>
    <span class="n">allow_partial</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">speed_uu_per_sec</span><span class="p">:</span> <span class="nb">float</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">3600.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Navigate a Character to a location using UE NavMesh (server-side async Reactor).</span>

<span class="sd">    Returns:</span>
<span class="sd">        dict: ``success``, ``message``, ``final_location`` and ``is_partial``.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">NavigateToLocationRequest</span><span class="p">(</span>
        <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
        <span class="n">target_location</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">target_location</span><span class="p">),</span>
        <span class="n">accept_radius</span><span class="o">=</span><span class="nb">float</span><span class="p">(</span><span class="n">accept_radius</span><span class="p">),</span>
        <span class="n">allow_partial</span><span class="o">=</span><span class="nb">bool</span><span class="p">(</span><span class="n">allow_partial</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="k">if</span> <span class="n">speed_uu_per_sec</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">speed_uu_per_sec</span> <span class="o">=</span> <span class="nb">float</span><span class="p">(</span><span class="n">speed_uu_per_sec</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">NavigateToLocationResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">NavigateToLocation</span><span class="p">(</span>
        <span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="p">{</span>
        <span class="s2">&quot;success&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">success</span><span class="p">),</span>
        <span class="s2">&quot;message&quot;</span><span class="p">:</span> <span class="nb">str</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">message</span><span class="p">),</span>
        <span class="s2">&quot;final_location&quot;</span><span class="p">:</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">final_location</span><span class="p">),</span>
        <span class="s2">&quot;is_partial&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">is_partial</span><span class="p">),</span>
    <span class="p">}</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.pick_up_object" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.pick_up_object</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.pick_up_object" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">pick_up_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span><span class="p">,</span>
    <span class="n">target_object_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span><span class="p">,</span>
    <span class="n">target_object_location</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">hand</span><span class="p">:</span> <span class="n"><span title="tongsim.type.rl_demo.RLDemoHandType">RLDemoHandType</span></span> <span class="o">=</span> <span class="n"><span title="tongsim.type.rl_demo.RLDemoHandType.HAND_RIGHT">HAND_RIGHT</span></span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Request the UE server to pick up the specified target actor.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">473</span>
<span class="normal">474</span>
<span class="normal">475</span>
<span class="normal">476</span>
<span class="normal">477</span>
<span class="normal">478</span>
<span class="normal">479</span>
<span class="normal">480</span>
<span class="normal">481</span>
<span class="normal">482</span>
<span class="normal">483</span>
<span class="normal">484</span>
<span class="normal">485</span>
<span class="normal">486</span>
<span class="normal">487</span>
<span class="normal">488</span>
<span class="normal">489</span>
<span class="normal">490</span>
<span class="normal">491</span>
<span class="normal">492</span>
<span class="normal">493</span>
<span class="normal">494</span>
<span class="normal">495</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">{</span><span class="s2">&quot;success&quot;</span><span class="p">:</span> <span class="kc">False</span><span class="p">,</span> <span class="s2">&quot;message&quot;</span><span class="p">:</span> <span class="s2">&quot;&quot;</span><span class="p">})</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">pick_up_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">,</span>
    <span class="n">target_object_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">,</span>
    <span class="n">target_object_location</span><span class="p">:</span> <span class="n">Vector3</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">hand</span><span class="p">:</span> <span class="n">RLDemoHandType</span> <span class="o">=</span> <span class="n">RLDemoHandType</span><span class="o">.</span><span class="n">HAND_RIGHT</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Request the UE server to pick up the specified target actor.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">PickUpObjectRequest</span><span class="p">(</span>
        <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
        <span class="n">hand</span><span class="o">=</span><span class="nb">int</span><span class="p">(</span><span class="n">hand</span><span class="p">),</span>
        <span class="n">target_object_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">target_object_id</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="k">if</span> <span class="n">target_object_location</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">target_object_location</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">target_object_location</span><span class="p">))</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">PickUpObjectResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">PickUpObject</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span><span class="p">)</span>
    <span class="k">return</span> <span class="p">{</span><span class="s2">&quot;success&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">success</span><span class="p">),</span> <span class="s2">&quot;message&quot;</span><span class="p">:</span> <span class="nb">str</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">message</span><span class="p">)}</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.drop_object" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.drop_object</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.drop_object" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">drop_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="bytes">bytes</span></span> <span class="o">|</span> <span class="n"><span title="str">str</span></span> <span class="o">|</span> <span class="n"><span title="dict">dict</span></span><span class="p">,</span>
    <span class="n">target_drop_location</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">hand</span><span class="p">:</span> <span class="n"><span title="tongsim.type.rl_demo.RLDemoHandType">RLDemoHandType</span></span> <span class="o">=</span> <span class="n"><span title="tongsim.type.rl_demo.RLDemoHandType.HAND_RIGHT">HAND_RIGHT</span></span><span class="p">,</span>
    <span class="n">enable_physics</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">False</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Request the UE server to drop an object (placeholder Reactor endpoint).</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">497</span>
<span class="normal">498</span>
<span class="normal">499</span>
<span class="normal">500</span>
<span class="normal">501</span>
<span class="normal">502</span>
<span class="normal">503</span>
<span class="normal">504</span>
<span class="normal">505</span>
<span class="normal">506</span>
<span class="normal">507</span>
<span class="normal">508</span>
<span class="normal">509</span>
<span class="normal">510</span>
<span class="normal">511</span>
<span class="normal">512</span>
<span class="normal">513</span>
<span class="normal">514</span>
<span class="normal">515</span>
<span class="normal">516</span>
<span class="normal">517</span>
<span class="normal">518</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">{</span><span class="s2">&quot;success&quot;</span><span class="p">:</span> <span class="kc">False</span><span class="p">,</span> <span class="s2">&quot;message&quot;</span><span class="p">:</span> <span class="s2">&quot;&quot;</span><span class="p">})</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">drop_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="nb">bytes</span> <span class="o">|</span> <span class="nb">str</span> <span class="o">|</span> <span class="nb">dict</span><span class="p">,</span>
    <span class="n">target_drop_location</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">hand</span><span class="p">:</span> <span class="n">RLDemoHandType</span> <span class="o">=</span> <span class="n">RLDemoHandType</span><span class="o">.</span><span class="n">HAND_RIGHT</span><span class="p">,</span>
    <span class="n">enable_physics</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">False</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Request the UE server to drop an object (placeholder Reactor endpoint).</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">DropObjectRequest</span><span class="p">(</span>
        <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
        <span class="n">hand</span><span class="o">=</span><span class="nb">int</span><span class="p">(</span><span class="n">hand</span><span class="p">),</span>
        <span class="n">target_drop_location</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">target_drop_location</span><span class="p">),</span>
        <span class="n">enable_physics</span><span class="o">=</span><span class="nb">bool</span><span class="p">(</span><span class="n">enable_physics</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">DropObjectResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">DropObject</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span><span class="p">)</span>
    <span class="k">return</span> <span class="p">{</span><span class="s2">&quot;success&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">success</span><span class="p">),</span> <span class="s2">&quot;message&quot;</span><span class="p">:</span> <span class="nb">str</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">message</span><span class="p">)}</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.exec_console_command" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.exec_console_command</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.exec_console_command" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">exec_console_command</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">command</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">write_to_log</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">2.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Execute a UE console command such as <code>stat fps</code> or <code>r.Streaming.PoolSize 4000</code>.</p>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>bool</code></td>            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>True when the command was accepted (console output text is unavailable).</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">369</span>
<span class="normal">370</span>
<span class="normal">371</span>
<span class="normal">372</span>
<span class="normal">373</span>
<span class="normal">374</span>
<span class="normal">375</span>
<span class="normal">376</span>
<span class="normal">377</span>
<span class="normal">378</span>
<span class="normal">379</span>
<span class="normal">380</span>
<span class="normal">381</span>
<span class="normal">382</span>
<span class="normal">383</span>
<span class="normal">384</span>
<span class="normal">385</span>
<span class="normal">386</span>
<span class="normal">387</span>
<span class="normal">388</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">exec_console_command</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">command</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">write_to_log</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">2.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Execute a UE console command such as ``stat fps`` or ``r.Streaming.PoolSize 4000``.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True when the command was accepted (console output text is unavailable).</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">ExecConsoleCommandRequest</span><span class="p">(</span><span class="n">command</span><span class="o">=</span><span class="n">command</span><span class="p">,</span> <span class="n">write_to_log</span><span class="o">=</span><span class="n">write_to_log</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">ExecConsoleCommandResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">ExecConsoleCommand</span><span class="p">(</span>
        <span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="nb">bool</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">success</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.single_line_trace_by_object" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.single_line_trace_by_object</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.single_line_trace_by_object" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">single_line_trace_by_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">jobs</span><span class="p">:</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">],</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">]</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Run batch SingleLineTraceByObject requests and return hit summaries.</p>


<p><span class="doc-section-title">Parameters:</span></p>
    <table>
      <thead>
        <tr>
          <th>Name</th>
          <th>Type</th>
          <th>Description</th>
          <th>Default</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                <code>jobs</code>
            </td>
            <td>
                  <code><span title="list">list</span>[<span title="dict">dict</span>]</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Each job describes <code>start</code>/<code>end</code> vectors, collision object types,
optional <code>trace_complex</code> flag and <code>actors_to_ignore</code> collection.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>timeout</code>
            </td>
            <td>
                  <code><span title="float">float</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>RPC timeout in seconds.</p>
              </div>
            </td>
            <td>
                  <code>5.0</code>
            </td>
          </tr>
      </tbody>
    </table>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><span title="list">list</span>[<span title="dict">dict</span>]</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>list[dict]: Per-job results including <code>job_index</code>, <code>blocking_hit</code>, <code>distance</code>, <code>impact_point</code>
and optional <code>actor_state</code>.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">822</span>
<span class="normal">823</span>
<span class="normal">824</span>
<span class="normal">825</span>
<span class="normal">826</span>
<span class="normal">827</span>
<span class="normal">828</span>
<span class="normal">829</span>
<span class="normal">830</span>
<span class="normal">831</span>
<span class="normal">832</span>
<span class="normal">833</span>
<span class="normal">834</span>
<span class="normal">835</span>
<span class="normal">836</span>
<span class="normal">837</span>
<span class="normal">838</span>
<span class="normal">839</span>
<span class="normal">840</span>
<span class="normal">841</span>
<span class="normal">842</span>
<span class="normal">843</span>
<span class="normal">844</span>
<span class="normal">845</span>
<span class="normal">846</span>
<span class="normal">847</span>
<span class="normal">848</span>
<span class="normal">849</span>
<span class="normal">850</span>
<span class="normal">851</span>
<span class="normal">852</span>
<span class="normal">853</span>
<span class="normal">854</span>
<span class="normal">855</span>
<span class="normal">856</span>
<span class="normal">857</span>
<span class="normal">858</span>
<span class="normal">859</span>
<span class="normal">860</span>
<span class="normal">861</span>
<span class="normal">862</span>
<span class="normal">863</span>
<span class="normal">864</span>
<span class="normal">865</span>
<span class="normal">866</span>
<span class="normal">867</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">[])</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">single_line_trace_by_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">jobs</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">],</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Run batch SingleLineTraceByObject requests and return hit summaries.</span>

<span class="sd">    Args:</span>
<span class="sd">        jobs (list[dict]): Each job describes ``start``/``end`` vectors, collision object types,</span>
<span class="sd">            optional ``trace_complex`` flag and ``actors_to_ignore`` collection.</span>
<span class="sd">        timeout (float): RPC timeout in seconds.</span>

<span class="sd">    Returns:</span>
<span class="sd">        list[dict]: Per-job results including ``job_index``, ``blocking_hit``, ``distance``, ``impact_point``</span>
<span class="sd">            and optional ``actor_state``.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">BatchSingleLineTraceByObjectRequest</span><span class="p">()</span>
    <span class="k">for</span> <span class="n">j</span> <span class="ow">in</span> <span class="n">jobs</span><span class="p">:</span>
        <span class="n">job</span> <span class="o">=</span> <span class="n">req</span><span class="o">.</span><span class="n">jobs</span><span class="o">.</span><span class="n">add</span><span class="p">()</span>
        <span class="n">job</span><span class="o">.</span><span class="n">start</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">j</span><span class="p">[</span><span class="s2">&quot;start&quot;</span><span class="p">]))</span>
        <span class="n">job</span><span class="o">.</span><span class="n">end</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">j</span><span class="p">[</span><span class="s2">&quot;end&quot;</span><span class="p">]))</span>
        <span class="k">for</span> <span class="n">ot</span> <span class="ow">in</span> <span class="n">j</span><span class="o">.</span><span class="n">get</span><span class="p">(</span><span class="s2">&quot;object_types&quot;</span><span class="p">,</span> <span class="p">[]):</span>
            <span class="n">job</span><span class="o">.</span><span class="n">object_types</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="nb">int</span><span class="p">(</span><span class="n">ot</span><span class="p">))</span>
        <span class="k">if</span> <span class="s2">&quot;trace_complex&quot;</span> <span class="ow">in</span> <span class="n">j</span> <span class="ow">and</span> <span class="n">j</span><span class="p">[</span><span class="s2">&quot;trace_complex&quot;</span><span class="p">]</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span><span class="p">:</span>
            <span class="n">job</span><span class="o">.</span><span class="n">trace_complex</span> <span class="o">=</span> <span class="nb">bool</span><span class="p">(</span><span class="n">j</span><span class="p">[</span><span class="s2">&quot;trace_complex&quot;</span><span class="p">])</span>
        <span class="k">for</span> <span class="n">ig</span> <span class="ow">in</span> <span class="n">j</span><span class="o">.</span><span class="n">get</span><span class="p">(</span><span class="s2">&quot;actors_to_ignore&quot;</span><span class="p">,</span> <span class="p">[])</span> <span class="ow">or</span> <span class="p">[]:</span>
            <span class="n">job</span><span class="o">.</span><span class="n">actors_to_ignore</span><span class="o">.</span><span class="n">add</span><span class="p">()</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">ig</span><span class="p">))</span>

    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">resp</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">BatchSingleLineTraceByObject</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span><span class="p">)</span>

    <span class="n">out</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]</span> <span class="o">=</span> <span class="p">[]</span>
    <span class="k">for</span> <span class="n">r</span> <span class="ow">in</span> <span class="n">resp</span><span class="o">.</span><span class="n">results</span><span class="p">:</span>
        <span class="n">item</span> <span class="o">=</span> <span class="p">{</span>
            <span class="s2">&quot;job_index&quot;</span><span class="p">:</span> <span class="nb">int</span><span class="p">(</span><span class="n">r</span><span class="o">.</span><span class="n">job_index</span><span class="p">),</span>
            <span class="s2">&quot;blocking_hit&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">r</span><span class="o">.</span><span class="n">blocking_hit</span><span class="p">),</span>
            <span class="s2">&quot;distance&quot;</span><span class="p">:</span> <span class="nb">float</span><span class="p">(</span><span class="n">r</span><span class="o">.</span><span class="n">distance</span><span class="p">),</span>
            <span class="s2">&quot;impact_point&quot;</span><span class="p">:</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">r</span><span class="o">.</span><span class="n">impact_point</span><span class="p">),</span>
        <span class="p">}</span>
        <span class="k">if</span> <span class="n">r</span><span class="o">.</span><span class="n">HasField</span><span class="p">(</span><span class="s2">&quot;actor_state&quot;</span><span class="p">):</span>
            <span class="n">item</span><span class="p">[</span><span class="s2">&quot;actor_state&quot;</span><span class="p">]</span> <span class="o">=</span> <span class="n">_actor_state_to_dict</span><span class="p">(</span><span class="n">r</span><span class="o">.</span><span class="n">actor_state</span><span class="p">)</span>
        <span class="n">out</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="n">item</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">out</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.multi_line_trace_by_object" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.multi_line_trace_by_object</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.multi_line_trace_by_object" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">multi_line_trace_by_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">jobs</span><span class="p">:</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">],</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
    <span class="o">*</span><span class="p">,</span>
    <span class="n">enable_debug_draw</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">False</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">]</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Run batch MultiLineTraceByObject requests and collect ordered hit lists.</p>


<p><span class="doc-section-title">Parameters:</span></p>
    <table>
      <thead>
        <tr>
          <th>Name</th>
          <th>Type</th>
          <th>Description</th>
          <th>Default</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                <code>jobs</code>
            </td>
            <td>
                  <code><span title="list">list</span>[<span title="dict">dict</span>]</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Each job describes <code>start</code>/<code>end</code> vectors, collision object types,
optional <code>trace_complex</code> flag and <code>actors_to_ignore</code> collection.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>timeout</code>
            </td>
            <td>
                  <code><span title="float">float</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>RPC timeout in seconds.</p>
              </div>
            </td>
            <td>
                  <code>5.0</code>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>enable_debug_draw</code>
            </td>
            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Whether to render debug lines in UE.</p>
              </div>
            </td>
            <td>
                  <code>False</code>
            </td>
          </tr>
      </tbody>
    </table>


    <p><span class="doc-section-title">Returns:</span></p>
    <table>
      <thead>
        <tr>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td>
                  <code><span title="list">list</span>[<span title="dict">dict</span>]</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>list[dict]: Per-job results with <code>job_index</code> and <code>hits</code> entries containing <code>distance</code>,
<code>impact_point</code>, <code>impact_normal</code> and optional <code>actor_state</code>.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">869</span>
<span class="normal">870</span>
<span class="normal">871</span>
<span class="normal">872</span>
<span class="normal">873</span>
<span class="normal">874</span>
<span class="normal">875</span>
<span class="normal">876</span>
<span class="normal">877</span>
<span class="normal">878</span>
<span class="normal">879</span>
<span class="normal">880</span>
<span class="normal">881</span>
<span class="normal">882</span>
<span class="normal">883</span>
<span class="normal">884</span>
<span class="normal">885</span>
<span class="normal">886</span>
<span class="normal">887</span>
<span class="normal">888</span>
<span class="normal">889</span>
<span class="normal">890</span>
<span class="normal">891</span>
<span class="normal">892</span>
<span class="normal">893</span>
<span class="normal">894</span>
<span class="normal">895</span>
<span class="normal">896</span>
<span class="normal">897</span>
<span class="normal">898</span>
<span class="normal">899</span>
<span class="normal">900</span>
<span class="normal">901</span>
<span class="normal">902</span>
<span class="normal">903</span>
<span class="normal">904</span>
<span class="normal">905</span>
<span class="normal">906</span>
<span class="normal">907</span>
<span class="normal">908</span>
<span class="normal">909</span>
<span class="normal">910</span>
<span class="normal">911</span>
<span class="normal">912</span>
<span class="normal">913</span>
<span class="normal">914</span>
<span class="normal">915</span>
<span class="normal">916</span>
<span class="normal">917</span>
<span class="normal">918</span>
<span class="normal">919</span>
<span class="normal">920</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">[])</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">multi_line_trace_by_object</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">jobs</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">],</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
    <span class="o">*</span><span class="p">,</span>
    <span class="n">enable_debug_draw</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">False</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Run batch MultiLineTraceByObject requests and collect ordered hit lists.</span>

<span class="sd">    Args:</span>
<span class="sd">        jobs (list[dict]): Each job describes ``start``/``end`` vectors, collision object types,</span>
<span class="sd">            optional ``trace_complex`` flag and ``actors_to_ignore`` collection.</span>
<span class="sd">        timeout (float): RPC timeout in seconds.</span>
<span class="sd">        enable_debug_draw (bool): Whether to render debug lines in UE.</span>

<span class="sd">    Returns:</span>
<span class="sd">        list[dict]: Per-job results with ``job_index`` and ``hits`` entries containing ``distance``,</span>
<span class="sd">            ``impact_point``, ``impact_normal`` and optional ``actor_state``.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">BatchMultiLineTraceByObjectRequest</span><span class="p">()</span>
    <span class="n">req</span><span class="o">.</span><span class="n">enable_debug_draw</span> <span class="o">=</span> <span class="nb">bool</span><span class="p">(</span><span class="n">enable_debug_draw</span><span class="p">)</span>
    <span class="k">for</span> <span class="n">j</span> <span class="ow">in</span> <span class="n">jobs</span><span class="p">:</span>
        <span class="n">job</span> <span class="o">=</span> <span class="n">req</span><span class="o">.</span><span class="n">jobs</span><span class="o">.</span><span class="n">add</span><span class="p">()</span>
        <span class="n">job</span><span class="o">.</span><span class="n">start</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">j</span><span class="p">[</span><span class="s2">&quot;start&quot;</span><span class="p">]))</span>
        <span class="n">job</span><span class="o">.</span><span class="n">end</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">j</span><span class="p">[</span><span class="s2">&quot;end&quot;</span><span class="p">]))</span>
        <span class="k">for</span> <span class="n">ot</span> <span class="ow">in</span> <span class="n">j</span><span class="o">.</span><span class="n">get</span><span class="p">(</span><span class="s2">&quot;object_types&quot;</span><span class="p">,</span> <span class="p">[]):</span>
            <span class="n">job</span><span class="o">.</span><span class="n">object_types</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="nb">int</span><span class="p">(</span><span class="n">ot</span><span class="p">))</span>
        <span class="k">if</span> <span class="s2">&quot;trace_complex&quot;</span> <span class="ow">in</span> <span class="n">j</span> <span class="ow">and</span> <span class="n">j</span><span class="p">[</span><span class="s2">&quot;trace_complex&quot;</span><span class="p">]</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span><span class="p">:</span>
            <span class="n">job</span><span class="o">.</span><span class="n">trace_complex</span> <span class="o">=</span> <span class="nb">bool</span><span class="p">(</span><span class="n">j</span><span class="p">[</span><span class="s2">&quot;trace_complex&quot;</span><span class="p">])</span>
        <span class="k">for</span> <span class="n">ig</span> <span class="ow">in</span> <span class="n">j</span><span class="o">.</span><span class="n">get</span><span class="p">(</span><span class="s2">&quot;actors_to_ignore&quot;</span><span class="p">,</span> <span class="p">[])</span> <span class="ow">or</span> <span class="p">[]:</span>
            <span class="n">job</span><span class="o">.</span><span class="n">actors_to_ignore</span><span class="o">.</span><span class="n">add</span><span class="p">()</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">ig</span><span class="p">))</span>

    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">DemoRLServiceStub</span><span class="p">)</span>
    <span class="n">resp</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">BatchMultiLineTraceByObject</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span><span class="p">)</span>

    <span class="n">out</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]</span> <span class="o">=</span> <span class="p">[]</span>
    <span class="k">for</span> <span class="n">r</span> <span class="ow">in</span> <span class="n">resp</span><span class="o">.</span><span class="n">results</span><span class="p">:</span>
        <span class="n">item</span> <span class="o">=</span> <span class="p">{</span><span class="s2">&quot;job_index&quot;</span><span class="p">:</span> <span class="nb">int</span><span class="p">(</span><span class="n">r</span><span class="o">.</span><span class="n">job_index</span><span class="p">),</span> <span class="s2">&quot;hits&quot;</span><span class="p">:</span> <span class="p">[]}</span>
        <span class="k">for</span> <span class="n">h</span> <span class="ow">in</span> <span class="n">r</span><span class="o">.</span><span class="n">hits</span><span class="p">:</span>
            <span class="n">hit</span> <span class="o">=</span> <span class="p">{</span>
                <span class="s2">&quot;distance&quot;</span><span class="p">:</span> <span class="nb">float</span><span class="p">(</span><span class="n">h</span><span class="o">.</span><span class="n">distance</span><span class="p">),</span>
                <span class="s2">&quot;impact_point&quot;</span><span class="p">:</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">h</span><span class="o">.</span><span class="n">impact_point</span><span class="p">),</span>
                <span class="s2">&quot;impact_normal&quot;</span><span class="p">:</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">h</span><span class="o">.</span><span class="n">impact_normal</span><span class="p">),</span>
            <span class="p">}</span>
            <span class="k">if</span> <span class="nb">hasattr</span><span class="p">(</span><span class="n">h</span><span class="p">,</span> <span class="s2">&quot;actor_state&quot;</span><span class="p">)</span> <span class="ow">and</span> <span class="n">h</span><span class="o">.</span><span class="n">HasField</span><span class="p">(</span><span class="s2">&quot;actor_state&quot;</span><span class="p">):</span>
                <span class="n">hit</span><span class="p">[</span><span class="s2">&quot;actor_state&quot;</span><span class="p">]</span> <span class="o">=</span> <span class="n">_actor_state_to_dict</span><span class="p">(</span><span class="n">h</span><span class="o">.</span><span class="n">actor_state</span><span class="p">)</span>
            <span class="n">item</span><span class="p">[</span><span class="s2">&quot;hits&quot;</span><span class="p">]</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="n">hit</span><span class="p">)</span>
        <span class="n">out</span><span class="o">.</span><span class="n">append</span><span class="p">(</span><span class="n">item</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">out</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>
</div>
