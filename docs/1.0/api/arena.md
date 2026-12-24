---
title: "Arena"
archive_revision: "7d1d98f058e1bfcbd18c3d38ce15f566831c1379"
archive_toc: [{"title": "Arena", "id": "arena", "level": 1, "children": [{"title": "Key Functions", "id": "key-functions", "level": 2, "children": []}, {"title": "API References", "id": "api-references", "level": 2, "children": []}, {"title": "load_arena", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.load_arena", "level": 2, "children": []}, {"title": "reset_arena", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.reset_arena", "level": 2, "children": []}, {"title": "destroy_arena", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.destroy_arena", "level": 2, "children": []}, {"title": "list_arenas", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.list_arenas", "level": 2, "children": []}, {"title": "set_arena_visible", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.set_arena_visible", "level": 2, "children": []}, {"title": "spawn_actor_in_arena", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor_in_arena", "level": 2, "children": []}, {"title": "set_actor_pose_local", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_pose_local", "level": 2, "children": []}, {"title": "get_actor_pose_local", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_pose_local", "level": 2, "children": []}, {"title": "local_to_world", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.local_to_world", "level": 2, "children": []}, {"title": "world_to_local", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.world_to_local", "level": 2, "children": []}, {"title": "arena_simple_move_towards", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.arena_simple_move_towards", "level": 2, "children": []}, {"title": "arena_destroy_actor", "id": "tongsim.connection.grpc.unary_api.UnaryAPI.arena_destroy_actor", "level": 2, "children": []}]}]
---

<!-- Static API snapshot from 7d1d98f. No Python source is needed to build this page. -->
<div class="doc-archive">
<h1 id="arena">Arena<a class="headerlink" href="#arena" title="Permanent link">&para;</a></h1>
<p>Arena APIs expose level lifecycle and local-space actor utilities through
<code>UnaryAPI</code>.</p>
<h2 id="key-functions">Key Functions<a class="headerlink" href="#key-functions" title="Permanent link">&para;</a></h2>
<ul>
<li><code>load_arena</code>: Load an arena level asset using an anchor transform and return
  the arena GUID.</li>
<li><code>reset_arena</code> / <code>destroy_arena</code>: Reset or tear down an arena identified by
  its GUID.</li>
<li><code>list_arenas</code>: Inspect all arenas currently loaded on the server, including
  visibility and actor counts.</li>
<li><code>set_arena_visible</code>: Toggle whether an arena participates in rendering and
  gameplay logic.</li>
<li><code>spawn_actor_in_arena</code>: Spawn an actor inside the arena's local coordinate
  system.</li>
<li><code>set_actor_pose_local</code> / <code>get_actor_pose_local</code>: Write or read an actor's
  transform expressed in local arena coordinates.</li>
<li><code>local_to_world</code> / <code>world_to_local</code>: Convert transforms between arena-local
  and world space.</li>
<li><code>arena_simple_move_towards</code>: Drive a pawn toward a target in arena-local
  space using the built-in simple movement helper.</li>
<li><code>arena_destroy_actor</code>: Remove an actor from the arena.</li>
</ul>
<h2 id="api-references">API References<a class="headerlink" href="#api-references" title="Permanent link">&para;</a></h2>


<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.load_arena" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.load_arena</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.load_arena" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">load_arena</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">level_asset_path</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">anchor</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
    <span class="n">make_visible</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="str">str</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Dynamically load an arena level and return its GUID identifier.</p>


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
<td><code>str</code></td>            <td>
                  <code><span title="str">str</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Arena GUID string.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">524</span>
<span class="normal">525</span>
<span class="normal">526</span>
<span class="normal">527</span>
<span class="normal">528</span>
<span class="normal">529</span>
<span class="normal">530</span>
<span class="normal">531</span>
<span class="normal">532</span>
<span class="normal">533</span>
<span class="normal">534</span>
<span class="normal">535</span>
<span class="normal">536</span>
<span class="normal">537</span>
<span class="normal">538</span>
<span class="normal">539</span>
<span class="normal">540</span>
<span class="normal">541</span>
<span class="normal">542</span>
<span class="normal">543</span>
<span class="normal">544</span>
<span class="normal">545</span>
<span class="normal">546</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="s2">&quot;&quot;</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">load_arena</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">level_asset_path</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">anchor</span><span class="p">:</span> <span class="n">Transform</span><span class="p">,</span>
    <span class="n">make_visible</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">str</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Dynamically load an arena level and return its GUID identifier.</span>

<span class="sd">    Returns:</span>
<span class="sd">        str: Arena GUID string.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">LoadArenaRequest</span><span class="p">(</span>
        <span class="n">level_asset_path</span><span class="o">=</span><span class="n">level_asset_path</span><span class="p">,</span>
        <span class="n">anchor</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">anchor</span><span class="p">),</span>
        <span class="n">make_visible</span><span class="o">=</span><span class="n">make_visible</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">LoadArenaResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">LoadArena</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">10.0</span><span class="p">)</span>
    <span class="c1"># arena_id.id.guid: bytes(16, UE FGuid LE)</span>
    <span class="k">return</span> <span class="n">_fguid_bytes_to_str</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">arena_id</span><span class="o">.</span><span class="n">guid</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.reset_arena" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.reset_arena</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.reset_arena" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">reset_arena</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Reset the specified arena to its initial state.</p>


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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">563</span>
<span class="normal">564</span>
<span class="normal">565</span>
<span class="normal">566</span>
<span class="normal">567</span>
<span class="normal">568</span>
<span class="normal">569</span>
<span class="normal">570</span>
<span class="normal">571</span>
<span class="normal">572</span>
<span class="normal">573</span>
<span class="normal">574</span>
<span class="normal">575</span>
<span class="normal">576</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">reset_arena</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Reset the specified arena to its initial state.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">ResetArena</span><span class="p">(</span>
        <span class="n">ResetArenaRequest</span><span class="p">(</span><span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">)),</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">30.0</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.destroy_arena" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.destroy_arena</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.destroy_arena" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">destroy_arena</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Destroy a loaded arena instance.</p>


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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">548</span>
<span class="normal">549</span>
<span class="normal">550</span>
<span class="normal">551</span>
<span class="normal">552</span>
<span class="normal">553</span>
<span class="normal">554</span>
<span class="normal">555</span>
<span class="normal">556</span>
<span class="normal">557</span>
<span class="normal">558</span>
<span class="normal">559</span>
<span class="normal">560</span>
<span class="normal">561</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">destroy_arena</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Destroy a loaded arena instance.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">DestroyArena</span><span class="p">(</span>
        <span class="n">DestroyArenaRequest</span><span class="p">(</span><span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">)),</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">5.0</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.list_arenas" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.list_arenas</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.list_arenas" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">list_arenas</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="list">list</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span><span class="p">]</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>List all arena instances with resource path, anchor, visibility and actor count.</p>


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
                <p>list[dict]: Entries include <code>id</code>, <code>asset_path</code>, <code>anchor</code>, <code>is_loaded</code>, <code>is_visible</code> and <code>num_actors</code>.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">596</span>
<span class="normal">597</span>
<span class="normal">598</span>
<span class="normal">599</span>
<span class="normal">600</span>
<span class="normal">601</span>
<span class="normal">602</span>
<span class="normal">603</span>
<span class="normal">604</span>
<span class="normal">605</span>
<span class="normal">606</span>
<span class="normal">607</span>
<span class="normal">608</span>
<span class="normal">609</span>
<span class="normal">610</span>
<span class="normal">611</span>
<span class="normal">612</span>
<span class="normal">613</span>
<span class="normal">614</span>
<span class="normal">615</span>
<span class="normal">616</span>
<span class="normal">617</span>
<span class="normal">618</span>
<span class="normal">619</span>
<span class="normal">620</span>
<span class="normal">621</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">[])</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">list_arenas</span><span class="p">(</span><span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    List all arena instances with resource path, anchor, visibility and actor count.</span>

<span class="sd">    Returns:</span>
<span class="sd">        list[dict]: Entries include ``id``, ``asset_path``, ``anchor``, ``is_loaded``, ``is_visible`` and ``num_actors``.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">ListArenasResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">ListArenas</span><span class="p">(</span>
        <span class="n">ListArenasRequest</span><span class="p">(),</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span>
    <span class="p">)</span>
    <span class="n">out</span><span class="p">:</span> <span class="nb">list</span><span class="p">[</span><span class="nb">dict</span><span class="p">]</span> <span class="o">=</span> <span class="p">[]</span>
    <span class="k">for</span> <span class="n">a</span> <span class="ow">in</span> <span class="n">resp</span><span class="o">.</span><span class="n">arenas</span><span class="p">:</span>
        <span class="n">out</span><span class="o">.</span><span class="n">append</span><span class="p">(</span>
            <span class="p">{</span>
                <span class="s2">&quot;id&quot;</span><span class="p">:</span> <span class="n">_fguid_bytes_to_str</span><span class="p">(</span><span class="n">a</span><span class="o">.</span><span class="n">arena_id</span><span class="o">.</span><span class="n">guid</span><span class="p">),</span>
                <span class="s2">&quot;asset_path&quot;</span><span class="p">:</span> <span class="n">a</span><span class="o">.</span><span class="n">asset_path</span><span class="p">,</span>
                <span class="s2">&quot;anchor&quot;</span><span class="p">:</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">a</span><span class="o">.</span><span class="n">anchor</span><span class="p">),</span>
                <span class="s2">&quot;is_loaded&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">a</span><span class="o">.</span><span class="n">is_loaded</span><span class="p">),</span>
                <span class="s2">&quot;is_visible&quot;</span><span class="p">:</span> <span class="nb">bool</span><span class="p">(</span><span class="n">a</span><span class="o">.</span><span class="n">is_visible</span><span class="p">),</span>
                <span class="s2">&quot;num_actors&quot;</span><span class="p">:</span> <span class="nb">int</span><span class="p">(</span><span class="n">a</span><span class="o">.</span><span class="n">num_actors</span><span class="p">),</span>
            <span class="p">}</span>
        <span class="p">)</span>
    <span class="k">return</span> <span class="n">out</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.set_arena_visible" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.set_arena_visible</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.set_arena_visible" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">set_arena_visible</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n">visible</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Toggle arena visibility for rendering and logic.</p>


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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">578</span>
<span class="normal">579</span>
<span class="normal">580</span>
<span class="normal">581</span>
<span class="normal">582</span>
<span class="normal">583</span>
<span class="normal">584</span>
<span class="normal">585</span>
<span class="normal">586</span>
<span class="normal">587</span>
<span class="normal">588</span>
<span class="normal">589</span>
<span class="normal">590</span>
<span class="normal">591</span>
<span class="normal">592</span>
<span class="normal">593</span>
<span class="normal">594</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">set_arena_visible</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span> <span class="n">visible</span><span class="p">:</span> <span class="nb">bool</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Toggle arena visibility for rendering and logic.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SetArenaVisible</span><span class="p">(</span>
        <span class="n">SetArenaVisibleRequest</span><span class="p">(</span><span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span> <span class="n">visible</span><span class="o">=</span><span class="n">visible</span><span class="p">),</span>
        <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor_in_arena" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor_in_arena</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor_in_arena" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">spawn_actor_in_arena</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">class_path</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">local_transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Spawn an actor inside an arena's local coordinate system and return its identity.</p>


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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">623</span>
<span class="normal">624</span>
<span class="normal">625</span>
<span class="normal">626</span>
<span class="normal">627</span>
<span class="normal">628</span>
<span class="normal">629</span>
<span class="normal">630</span>
<span class="normal">631</span>
<span class="normal">632</span>
<span class="normal">633</span>
<span class="normal">634</span>
<span class="normal">635</span>
<span class="normal">636</span>
<span class="normal">637</span>
<span class="normal">638</span>
<span class="normal">639</span>
<span class="normal">640</span>
<span class="normal">641</span>
<span class="normal">642</span>
<span class="normal">643</span>
<span class="normal">644</span>
<span class="normal">645</span>
<span class="normal">646</span>
<span class="normal">647</span>
<span class="normal">648</span>
<span class="normal">649</span>
<span class="normal">650</span>
<span class="normal">651</span>
<span class="normal">652</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">spawn_actor_in_arena</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">class_path</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">local_transform</span><span class="p">:</span> <span class="n">Transform</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">5.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Spawn an actor inside an arena&#39;s local coordinate system and return its identity.</span>

<span class="sd">    Returns:</span>
<span class="sd">        dict | None: Dictionary with ``id``, ``name`` and ``class_path``.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">SpawnActorInArenaRequest</span><span class="p">(</span>
        <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span>
        <span class="n">class_path</span><span class="o">=</span><span class="n">class_path</span><span class="p">,</span>
        <span class="n">local_transform</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">local_transform</span><span class="p">),</span>
    <span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">SpawnActorInArenaResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SpawnActorInArena</span><span class="p">(</span>
        <span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span>
    <span class="p">)</span>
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


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_pose_local" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_pose_local</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_pose_local" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">set_actor_pose_local</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">local_transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
    <span class="n">reset_physics</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Place an actor at an arena-local transform (converted to world space and teleported).</p>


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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">654</span>
<span class="normal">655</span>
<span class="normal">656</span>
<span class="normal">657</span>
<span class="normal">658</span>
<span class="normal">659</span>
<span class="normal">660</span>
<span class="normal">661</span>
<span class="normal">662</span>
<span class="normal">663</span>
<span class="normal">664</span>
<span class="normal">665</span>
<span class="normal">666</span>
<span class="normal">667</span>
<span class="normal">668</span>
<span class="normal">669</span>
<span class="normal">670</span>
<span class="normal">671</span>
<span class="normal">672</span>
<span class="normal">673</span>
<span class="normal">674</span>
<span class="normal">675</span>
<span class="normal">676</span>
<span class="normal">677</span>
<span class="normal">678</span>
<span class="normal">679</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">set_actor_pose_local</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">actor_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">local_transform</span><span class="p">:</span> <span class="n">Transform</span><span class="p">,</span>
    <span class="n">reset_physics</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">True</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Place an actor at an arena-local transform (converted to world space and teleported).</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SetActorPoseLocal</span><span class="p">(</span>
        <span class="n">SetActorPoseLocalRequest</span><span class="p">(</span>
            <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span>
            <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
            <span class="n">local_transform</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">local_transform</span><span class="p">),</span>
            <span class="n">reset_physics</span><span class="o">=</span><span class="n">reset_physics</span><span class="p">,</span>
        <span class="p">),</span>
        <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_pose_local" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_pose_local</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_pose_local" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">get_actor_pose_local</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Retrieve an actor's transform expressed in arena-local coordinates.</p>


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
                  <code><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Transform | None: Arena-local transform, or <code>None</code> on failure.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">681</span>
<span class="normal">682</span>
<span class="normal">683</span>
<span class="normal">684</span>
<span class="normal">685</span>
<span class="normal">686</span>
<span class="normal">687</span>
<span class="normal">688</span>
<span class="normal">689</span>
<span class="normal">690</span>
<span class="normal">691</span>
<span class="normal">692</span>
<span class="normal">693</span>
<span class="normal">694</span>
<span class="normal">695</span>
<span class="normal">696</span>
<span class="normal">697</span>
<span class="normal">698</span>
<span class="normal">699</span>
<span class="normal">700</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">get_actor_pose_local</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="nb">str</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Transform</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Retrieve an actor&#39;s transform expressed in arena-local coordinates.</span>

<span class="sd">    Returns:</span>
<span class="sd">        Transform | None: Arena-local transform, or ``None`` on failure.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">GetActorPoseLocalResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">GetActorPoseLocal</span><span class="p">(</span>
        <span class="n">GetActorPoseLocalRequest</span><span class="p">(</span>
            <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span>
            <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">),</span>
        <span class="p">),</span>
        <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">local_transform</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.local_to_world" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.local_to_world</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.local_to_world" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">local_to_world</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">local_transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Convert an arena-local transform to a world transform.</p>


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
                  <code><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a> | None</code>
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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">702</span>
<span class="normal">703</span>
<span class="normal">704</span>
<span class="normal">705</span>
<span class="normal">706</span>
<span class="normal">707</span>
<span class="normal">708</span>
<span class="normal">709</span>
<span class="normal">710</span>
<span class="normal">711</span>
<span class="normal">712</span>
<span class="normal">713</span>
<span class="normal">714</span>
<span class="normal">715</span>
<span class="normal">716</span>
<span class="normal">717</span>
<span class="normal">718</span>
<span class="normal">719</span>
<span class="normal">720</span>
<span class="normal">721</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">local_to_world</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span> <span class="n">local_transform</span><span class="p">:</span> <span class="n">Transform</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Transform</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert an arena-local transform to a world transform.</span>

<span class="sd">    Returns:</span>
<span class="sd">        Transform | None: World transform, or ``None`` on failure.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">LocalToWorldResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">LocalToWorld</span><span class="p">(</span>
        <span class="n">LocalToWorldRequest</span><span class="p">(</span>
            <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span>
            <span class="n">local</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">local_transform</span><span class="p">),</span>
        <span class="p">),</span>
        <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">world</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.world_to_local" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.world_to_local</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.world_to_local" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">world_to_local</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">world_transform</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a></span> <span class="o">|</span> <span class="kc">None</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Convert a world transform to arena-local space.</p>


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
                  <code><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform (tongsim.math.Transform)" href="../math/#tongsim.math.geometry.type.Transform">Transform</a> | None</code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Transform | None: Arena-local transform, or <code>None</code> on failure.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">723</span>
<span class="normal">724</span>
<span class="normal">725</span>
<span class="normal">726</span>
<span class="normal">727</span>
<span class="normal">728</span>
<span class="normal">729</span>
<span class="normal">730</span>
<span class="normal">731</span>
<span class="normal">732</span>
<span class="normal">733</span>
<span class="normal">734</span>
<span class="normal">735</span>
<span class="normal">736</span>
<span class="normal">737</span>
<span class="normal">738</span>
<span class="normal">739</span>
<span class="normal">740</span>
<span class="normal">741</span>
<span class="normal">742</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">None</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">world_to_local</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span> <span class="n">world_transform</span><span class="p">:</span> <span class="n">Transform</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Transform</span> <span class="o">|</span> <span class="kc">None</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert a world transform to arena-local space.</span>

<span class="sd">    Returns:</span>
<span class="sd">        Transform | None: Arena-local transform, or ``None`` on failure.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">resp</span><span class="p">:</span> <span class="n">WorldToLocalResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">WorldToLocal</span><span class="p">(</span>
        <span class="n">WorldToLocalRequest</span><span class="p">(</span>
            <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span>
            <span class="n">world</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">world_transform</span><span class="p">),</span>
        <span class="p">),</span>
        <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">local</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.arena_simple_move_towards" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.arena_simple_move_towards</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.arena_simple_move_towards" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">arena_simple_move_towards</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span>
    <span class="n">target_local_location</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span><span class="p">,</span>
    <span class="n">orientation_mode</span><span class="p">:</span> <span class="n"><span title="int">int</span></span> <span class="o">=</span> <span class="mi">0</span><span class="p">,</span>
    <span class="n">given_forward</span><span class="p">:</span> <span class="n"><span title="tongsim.math.Vector3">Vector3</span></span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">=</span> <span class="mf">3600.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="tuple">tuple</span></span><span class="p">[</span><span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span><span class="p">,</span> <span class="n"><span title="dict">dict</span></span> <span class="o">|</span> <span class="kc">None</span><span class="p">]</span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Move an arena-local actor toward a local target location.</p>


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
                <code>arena_id</code>
            </td>
            <td>
                  <code><span title="str">str</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Arena identifier.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>target_local_location</code>
            </td>
            <td>
                  <code><span title="tongsim.math.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Destination expressed in arena-local coordinates.</p>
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
                  <code><span title="int">int</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Orientation mode (0 keep current, 1 face movement, 2 given).</p>
              </div>
            </td>
            <td>
                  <code>0</code>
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
                <p>Forward vector used when <code>orientation_mode</code> is 2.</p>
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
                <p>tuple[Vector3 | None, dict | None]: Current location and optional hit metadata.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\connection\grpc\unary_api.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">779</span>
<span class="normal">780</span>
<span class="normal">781</span>
<span class="normal">782</span>
<span class="normal">783</span>
<span class="normal">784</span>
<span class="normal">785</span>
<span class="normal">786</span>
<span class="normal">787</span>
<span class="normal">788</span>
<span class="normal">789</span>
<span class="normal">790</span>
<span class="normal">791</span>
<span class="normal">792</span>
<span class="normal">793</span>
<span class="normal">794</span>
<span class="normal">795</span>
<span class="normal">796</span>
<span class="normal">797</span>
<span class="normal">798</span>
<span class="normal">799</span>
<span class="normal">800</span>
<span class="normal">801</span>
<span class="normal">802</span>
<span class="normal">803</span>
<span class="normal">804</span>
<span class="normal">805</span>
<span class="normal">806</span>
<span class="normal">807</span>
<span class="normal">808</span>
<span class="normal">809</span>
<span class="normal">810</span>
<span class="normal">811</span>
<span class="normal">812</span>
<span class="normal">813</span>
<span class="normal">814</span>
<span class="normal">815</span>
<span class="normal">816</span>
<span class="normal">817</span>
<span class="normal">818</span>
<span class="normal">819</span>
<span class="normal">820</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="p">(</span><span class="kc">None</span><span class="p">,</span> <span class="kc">None</span><span class="p">))</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">arena_simple_move_towards</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span>
    <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span>
    <span class="n">target_local_location</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span>
    <span class="n">orientation_mode</span><span class="p">:</span> <span class="nb">int</span> <span class="o">=</span> <span class="mi">0</span><span class="p">,</span>  <span class="c1"># 0 KEEP_CURRENT, 1 FACE_MOVEMENT, 2 GIVEN</span>
    <span class="n">given_forward</span><span class="p">:</span> <span class="n">Vector3</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="n">timeout</span><span class="p">:</span> <span class="nb">float</span> <span class="o">=</span> <span class="mf">3600.0</span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">tuple</span><span class="p">[</span><span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">,</span> <span class="nb">dict</span> <span class="o">|</span> <span class="kc">None</span><span class="p">]:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Move an arena-local actor toward a local target location.</span>

<span class="sd">    Args:</span>
<span class="sd">        arena_id (str): Arena identifier.</span>
<span class="sd">        target_local_location (Vector3): Destination expressed in arena-local coordinates.</span>
<span class="sd">        orientation_mode (int): Orientation mode (0 keep current, 1 face movement, 2 given).</span>
<span class="sd">        given_forward (Vector3 | None): Forward vector used when ``orientation_mode`` is 2.</span>
<span class="sd">        timeout (float): RPC timeout in seconds.</span>

<span class="sd">    Returns:</span>
<span class="sd">        tuple[Vector3 | None, dict | None]: Current location and optional hit metadata.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">SimpleMoveTowardsInArenaRequest</span><span class="p">(</span>
        <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span>
        <span class="n">target_local_location</span><span class="o">=</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">target_local_location</span><span class="p">),</span>
        <span class="n">orientation_mode</span><span class="o">=</span><span class="n">orientation_mode</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="k">if</span> <span class="n">orientation_mode</span> <span class="o">==</span> <span class="mi">2</span> <span class="ow">and</span> <span class="n">given_forward</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span><span class="p">:</span>
        <span class="n">req</span><span class="o">.</span><span class="n">given_forward</span><span class="o">.</span><span class="n">CopyFrom</span><span class="p">(</span><span class="n">sdk_to_proto</span><span class="p">(</span><span class="n">given_forward</span><span class="p">))</span>

    <span class="n">resp</span><span class="p">:</span> <span class="n">SimpleMoveTowardsInArenaResponse</span> <span class="o">=</span> <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">SimpleMoveTowardsInArena</span><span class="p">(</span>
        <span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="n">timeout</span>
    <span class="p">)</span>
    <span class="n">current_location</span> <span class="o">=</span> <span class="n">proto_to_sdk</span><span class="p">(</span><span class="n">resp</span><span class="o">.</span><span class="n">current_location</span><span class="p">)</span>
    <span class="n">hit_result</span> <span class="o">=</span> <span class="p">(</span>
        <span class="p">{</span><span class="s2">&quot;hit_actor&quot;</span><span class="p">:</span> <span class="n">resp</span><span class="o">.</span><span class="n">hit_result</span><span class="o">.</span><span class="n">hit_actor</span><span class="p">}</span>
        <span class="k">if</span> <span class="n">resp</span><span class="o">.</span><span class="n">HasField</span><span class="p">(</span><span class="s2">&quot;hit_result&quot;</span><span class="p">)</span>
        <span class="k">else</span> <span class="kc">None</span>
    <span class="p">)</span>
    <span class="k">return</span> <span class="n">current_location</span><span class="p">,</span> <span class="n">hit_result</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.connection.grpc.unary_api.UnaryAPI.arena_destroy_actor" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.connection.grpc.unary_api.UnaryAPI.arena_destroy_actor</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-async"><code>async</code></small>
      <small class="doc doc-label doc-label-staticmethod"><code>staticmethod</code></small>
  </span>

<a href="#tongsim.connection.grpc.unary_api.UnaryAPI.arena_destroy_actor" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">arena_destroy_actor</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.connection.grpc.core.GrpcConnection" href="../grpc/#tongsim.connection.grpc.core.GrpcConnection">GrpcConnection</a></span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="n"><span title="str">str</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Remove an actor that was spawned inside the specified arena.</p>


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
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">761</span>
<span class="normal">762</span>
<span class="normal">763</span>
<span class="normal">764</span>
<span class="normal">765</span>
<span class="normal">766</span>
<span class="normal">767</span>
<span class="normal">768</span>
<span class="normal">769</span>
<span class="normal">770</span>
<span class="normal">771</span>
<span class="normal">772</span>
<span class="normal">773</span>
<span class="normal">774</span>
<span class="normal">775</span>
<span class="normal">776</span>
<span class="normal">777</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="nd">@staticmethod</span>
<span class="nd">@safe_async_rpc</span><span class="p">(</span><span class="n">default</span><span class="o">=</span><span class="kc">False</span><span class="p">)</span>
<span class="k">async</span> <span class="k">def</span><span class="w"> </span><span class="nf">arena_destroy_actor</span><span class="p">(</span>
    <span class="n">conn</span><span class="p">:</span> <span class="n">GrpcConnection</span><span class="p">,</span> <span class="n">arena_id</span><span class="p">:</span> <span class="nb">str</span><span class="p">,</span> <span class="n">actor_id</span><span class="p">:</span> <span class="nb">str</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Remove an actor that was spawned inside the specified arena.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True on success.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">stub</span> <span class="o">=</span> <span class="n">conn</span><span class="o">.</span><span class="n">get_stub</span><span class="p">(</span><span class="n">ArenaServiceStub</span><span class="p">)</span>
    <span class="n">req</span> <span class="o">=</span> <span class="n">DestroyActorInArenaRequest</span><span class="p">(</span>
        <span class="n">arena_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">arena_id</span><span class="p">),</span> <span class="n">actor_id</span><span class="o">=</span><span class="n">_to_object_id</span><span class="p">(</span><span class="n">actor_id</span><span class="p">)</span>
    <span class="p">)</span>
    <span class="k">await</span> <span class="n">stub</span><span class="o">.</span><span class="n">DestroyActorInArena</span><span class="p">(</span><span class="n">req</span><span class="p">,</span> <span class="n">timeout</span><span class="o">=</span><span class="mf">2.0</span><span class="p">)</span>
    <span class="k">return</span> <span class="kc">True</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>
</div>
