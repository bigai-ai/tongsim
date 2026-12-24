---
title: "Voxel"
archive_revision: "7d1d98f058e1bfcbd18c3d38ce15f566831c1379"
archive_toc: [{"title": "Voxel Perception", "id": "voxel-perception", "level": 1, "children": [{"title": "Key Functions", "id": "key-functions", "level": 2, "children": []}, {"title": "API References", "id": "api-references", "level": 2, "children": []}, {"title": "query_voxel", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.query_voxel", "level": 2, "children": []}]}]
---

<!-- Static API snapshot from 7d1d98f. No Python source is needed to build this page. -->
<div class="doc-archive">
<h1 id="voxel-perception">Voxel Perception<a class="headerlink" href="#voxel-perception" title="Permanent link">&para;</a></h1>
<p>The voxel perception utilities allow clients to sample sparse volumetric data
around a specified region, which is useful for reinforcement learning and
planning workloads.</p>
<h2 id="key-functions">Key Functions<a class="headerlink" href="#key-functions" title="Permanent link">&para;</a></h2>
<ul>
<li><code>query_voxel</code>: Capture a voxel buffer around a transform with configurable
  resolution and extents.</li>
</ul>
<h2 id="api-references">API References<a class="headerlink" href="#api-references" title="Permanent link">&para;</a></h2>


<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.query_voxel" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.query_voxel</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.query_voxel" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">query_voxel</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
    <span class="n">voxel_num_x</span><span class="p">:</span> <span class="n"><span title="int">int</span></span><span class="p">,</span>
    <span class="n">voxel_num_y</span><span class="p">:</span> <span class="n"><span title="int">int</span></span><span class="p">,</span>
    <span class="n">voxel_num_z</span><span class="p">:</span> <span class="n"><span title="int">int</span></span><span class="p">,</span>
    <span class="n">box_extent</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">actors_to_ignore</span><span class="p">:</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="str">str</span></span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bytes">bytes</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Query voxel occupancy around a transform and return the raw buffer.</p>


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
                <code>transform</code>
            </td>
            <td>
                  <code><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>World transform at the center of the volume.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>voxel_num_x</code>
            </td>
            <td>
                  <code><span title="int">int</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Number of samples along the X axis.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>voxel_num_y</code>
            </td>
            <td>
                  <code><span title="int">int</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Number of samples along the Y axis.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>voxel_num_z</code>
            </td>
            <td>
                  <code><span title="int">int</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Number of samples along the Z axis.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>box_extent</code>
            </td>
            <td>
                  <code><span title="tongsim.math.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Half-extent of the query box in world units.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>actors_to_ignore</code>
            </td>
            <td>
                  <code><span title="list">list</span>[<span title="str">str</span>] | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Optional actor IDs excluded from sampling.</p>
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
                  <code>5.0</code>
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
<td><code>bytes</code></td>            <td>
                  <code><span title="bytes">bytes</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Serialized voxel data provided by the service.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">327</span>
<span class="normal">328</span>
<span class="normal">329</span>
<span class="normal">330</span>
<span class="normal">331</span>
<span class="normal">332</span>
<span class="normal">333</span>
<span class="normal">334</span>
<span class="normal">335</span>
<span class="normal">336</span>
<span class="normal">337</span>
<span class="normal">338</span>
<span class="normal">339</span>
<span class="normal">340</span>
<span class="normal">341</span>
<span class="normal">342</span>
<span class="normal">343</span>
<span class="normal">344</span>
<span class="normal">345</span>
<span class="normal">346</span>
<span class="normal">347</span>
<span class="normal">348</span>
<span class="normal">349</span>
<span class="normal">350</span>
<span class="normal">351</span>
<span class="normal">352</span>
<span class="normal">353</span>
<span class="normal">354</span>
<span class="normal">355</span>
<span class="normal">356</span>
<span class="normal">357</span>
<span class="normal">358</span>
<span class="normal">359</span>
<span class="normal">360</span>
<span class="normal">361</span>
<span class="normal">362</span>
<span class="normal">363</span>
<span class="normal">364</span>
<span class="normal">365</span>
<span class="normal">366</span>
<span class="normal">367</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">query_voxel</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">transform</span><span class="p">:</span> <span class="n">Transform</span><span class="p">,</span>
    <span class="n">voxel_num_x</span><span class="p">:</span> <span class="nb">int</span><span class="p">,</span>
    <span class="n">voxel_num_y</span><span class="p">:</span> <span class="nb">int</span><span class="p">,</span>
    <span class="n">voxel_num_z</span><span class="p">:</span> <span class="nb">int</span><span class="p">,</span>
    <span class="n">box_extent</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">actors_to_ignore</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">str</span><span class="p">]</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bytes</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Query voxel occupancy around a transform and return the raw buffer.</span>

<span class="sd">    Args:</span>
<span class="sd">        transform (Transform): World transform at the center of the volume.</span>
<span class="sd">        voxel_num_x (int): Number of samples along the X axis.</span>
<span class="sd">        voxel_num_y (int): Number of samples along the Y axis.</span>
<span class="sd">        voxel_num_z (int): Number of samples along the Z axis.</span>
<span class="sd">        box_extent (Vector3): Half-extent of the query box in world units.</span>
<span class="sd">        actors_to_ignore (list[str] | None): Optional actor IDs excluded from sampling.</span>
<span class="sd">        timeout (float): RPC timeout in seconds.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bytes: Serialized voxel data provided by the service.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">if</span> <span class="n">actors_to_ignore</span> <span class="ow">is</span> <span class="kc">None</span><span class="p">:</span>
        <span class="n">actors_to_ignore</span> <span class="o">=</span> <span class="p">[]</span>

    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">VoxelServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">QueryVoxelRequest</span><span class="p">(</span>
        <span class="n">transform</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">transform</span><span class="p">),</span>
        <span class="n">voxel_num_x</span><span class="o">=</span><span class="n">voxel_num_x</span><span class="p">,</span>
        <span class="n">voxel_num_y</span><span class="o">=</span><span class="n">voxel_num_y</span><span class="p">,</span>
        <span class="n">voxel_num_z</span><span class="o">=</span><span class="n">voxel_num_z</span><span class="p">,</span>
        <span class="n">extent</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">box_extent</span><span class="p">),</span>
        <span class="n">ActorsToIgnore</span><span class="o">=</span><span class="p">[</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">)</span> <span class="k">for</span> <span class="n">actor_id</span> <span class="ow">in</span> <span class="n">actors_to_ignore</span><span class="p">],</span>
    <span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">Voxel</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">QueryVoxel</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">resp</span><span class="o">.</span><span class="n">voxel_buffer</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>
</div>
