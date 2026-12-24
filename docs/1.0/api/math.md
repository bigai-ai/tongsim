---
title: "Math Types"
archive_revision: "7d1d98f058e1bfcbd18c3d38ce15f566831c1379"
archive_toc: [{"title": "Math Types", "id": "math-types", "level": 1, "children": [{"title": "Key Types", "id": "key-types", "level": 2, "children": []}, {"title": "Helper functions", "id": "helper-functions", "level": 2, "children": []}, {"title": "API References", "id": "api-references", "level": 2, "children": []}, {"title": "Pose", "id": "tongsim.math.geometry.type.Pose", "level": 2, "children": [{"title": "copy", "id": "tongsim.math.geometry.type.Pose.copy", "level": 3, "children": []}, {"title": "to_transform", "id": "tongsim.math.geometry.type.Pose.to_transform", "level": 3, "children": []}]}, {"title": "Transform", "id": "tongsim.math.geometry.type.Transform", "level": 2, "children": [{"title": "copy", "id": "tongsim.math.geometry.type.Transform.copy", "level": 3, "children": []}, {"title": "to_matrix", "id": "tongsim.math.geometry.type.Transform.to_matrix", "level": 3, "children": []}, {"title": "transform_vector3", "id": "tongsim.math.geometry.type.Transform.transform_vector3", "level": 3, "children": []}, {"title": "inverse", "id": "tongsim.math.geometry.type.Transform.inverse", "level": 3, "children": []}]}, {"title": "AABB", "id": "tongsim.math.geometry.type.AABB", "level": 2, "children": [{"title": "deepcopy", "id": "tongsim.math.geometry.type.AABB.deepcopy", "level": 3, "children": []}, {"title": "center", "id": "tongsim.math.geometry.type.AABB.center", "level": 3, "children": []}, {"title": "extent", "id": "tongsim.math.geometry.type.AABB.extent", "level": 3, "children": []}, {"title": "contains_point", "id": "tongsim.math.geometry.type.AABB.contains_point", "level": 3, "children": []}]}, {"title": "degrees_to_radians", "id": "tongsim.math.geometry.geometry.degrees_to_radians", "level": 2, "children": []}, {"title": "radians_to_degrees", "id": "tongsim.math.geometry.geometry.radians_to_degrees", "level": 2, "children": []}, {"title": "euler_to_quaternion", "id": "tongsim.math.geometry.geometry.euler_to_quaternion", "level": 2, "children": []}, {"title": "quaternion_to_euler", "id": "tongsim.math.geometry.geometry.quaternion_to_euler", "level": 2, "children": []}, {"title": "calc_camera_look_at_rotation", "id": "tongsim.math.geometry.geometry.calc_camera_look_at_rotation", "level": 2, "children": []}, {"title": "dot", "id": "tongsim.math.geometry.geometry.dot", "level": 2, "children": []}, {"title": "cross", "id": "tongsim.math.geometry.geometry.cross", "level": 2, "children": []}, {"title": "normalize", "id": "tongsim.math.geometry.geometry.normalize", "level": 2, "children": []}, {"title": "length", "id": "tongsim.math.geometry.geometry.length", "level": 2, "children": []}, {"title": "lerp", "id": "tongsim.math.geometry.geometry.lerp", "level": 2, "children": []}]}]
---

<!-- Static API snapshot from 7d1d98f. No Python source is needed to build this page. -->
<div class="doc-archive">
<h1 id="math-types"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="m12 2 4 4h-3v7.85l6.53 3.76L21 15.03l1.5 5.47-5.5 1.46 1.53-2.61L12 15.58l-6.53 3.77L7 21.96 1.5 20.5 3 15.03l1.47 2.58L11 13.85V6H8z"/></svg></span> Math Types<a class="headerlink" href="#math-types" title="Permanent link">&para;</a></h1>
<p>The SDK ships a small math layer used across the runtime and gRPC APIs:</p>
<ul>
<li><code>Vector3</code> / <code>Quaternion</code>: lightweight 3D vector and rotation types (provided by <code>pyglm</code>)</li>
<li><code>Transform</code> / <code>Pose</code> / <code>AABB</code>: convenience wrappers for common spatial data</li>
<li>Helpers for conversion and geometry operations</li>
</ul>
<div class="admonition note">
<p class="admonition-title"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="M11 9h2V7h-2m1 13c-4.41 0-8-3.59-8-8s3.59-8 8-8 8 3.59 8 8-3.59 8-8 8m0-18A10 10 0 0 0 2 12a10 10 0 0 0 10 10 10 10 0 0 0 10-10A10 10 0 0 0 12 2m-1 15h2v-6h-2z"/></svg></span> Units</p>
<p>TongSIM Lite follows Unreal Engine conventions: positions are in <strong>centimeters</strong> (UU).</p>
</div>
<hr />
<h2 id="key-types"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="M11 13.5v8H3v-8zm-2 2H5v4h4zM12 2l5.5 9h-11zm0 3.86L10.08 9h3.84zM17.5 13c2.5 0 4.5 2 4.5 4.5S20 22 17.5 22 13 20 13 17.5s2-4.5 4.5-4.5m0 2a2.5 2.5 0 0 0-2.5 2.5 2.5 2.5 0 0 0 2.5 2.5 2.5 2.5 0 0 0 2.5-2.5 2.5 2.5 0 0 0-2.5-2.5"/></svg></span> Key Types<a class="headerlink" href="#key-types" title="Permanent link">&para;</a></h2>
<table>
<thead>
<tr>
<th>Type</th>
<th>What it represents</th>
<th>Typical usage</th>
</tr>
</thead>
<tbody>
<tr>
<td><code>Vector3</code></td>
<td>3D vector</td>
<td>positions, extents, directions</td>
</tr>
<tr>
<td><code>Quaternion</code></td>
<td>rotation</td>
<td>orientation for cameras/actors</td>
</tr>
<tr>
<td><code>Transform</code></td>
<td>location + rotation + scale</td>
<td>gRPC transforms, coordinate conversion</td>
</tr>
<tr>
<td><code>Pose</code></td>
<td>location + rotation</td>
<td>simple pose passing</td>
</tr>
<tr>
<td><code>AABB</code></td>
<td>axis-aligned bounding box</td>
<td>bounding/overlap checks in Python</td>
</tr>
</tbody>
</table>
<hr />
<h2 id="helper-functions"><span class="twemoji"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="M15.6 5.29c-1.1-.1-2.07.71-2.17 1.82L13.18 10H16v2h-3l-.44 5.07a3.986 3.986 0 0 1-4.33 3.63 4 4 0 0 1-3.06-1.87l1.5-1.5c.24.74.9 1.31 1.73 1.38 1.1.1 2.07-.71 2.17-1.82L11 12H8v-2h3.17l.27-3.07c.19-2.2 2.13-3.83 4.33-3.63 1.31.11 2.41.84 3.06 1.87l-1.5 1.5c-.24-.74-.9-1.31-1.73-1.38"/></svg></span> Helper functions<a class="headerlink" href="#helper-functions" title="Permanent link">&para;</a></h2>
<ul>
<li><code>dot</code>, <code>cross</code>, <code>normalize</code>, <code>length</code>, <code>lerp</code></li>
<li><code>degrees_to_radians</code>, <code>radians_to_degrees</code></li>
<li><code>euler_to_quaternion</code>, <code>quaternion_to_euler</code></li>
<li><code>calc_camera_look_at_rotation</code></li>
</ul>
<hr />
<h2 id="api-references">API References<a class="headerlink" href="#api-references" title="Permanent link">&para;</a></h2>


<div class="doc doc-object doc-class">



<h2 id="tongsim.math.geometry.type.Pose" class="doc doc-heading">
            <span class="doc doc-object-name doc-class-name">tongsim.math.geometry.type.Pose</span>


<a href="#tongsim.math.geometry.type.Pose" class="headerlink" title="Permanent link">&para;</a></h2>


    <div class="doc doc-contents first">


        <p>A lightweight container that groups <code>location</code> and <code>rotation</code> as a pose.</p>







              <details class="quote">
                <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
                <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">16</span>
<span class="normal">17</span>
<span class="normal">18</span>
<span class="normal">19</span>
<span class="normal">20</span>
<span class="normal">21</span>
<span class="normal">22</span>
<span class="normal">23</span>
<span class="normal">24</span>
<span class="normal">25</span>
<span class="normal">26</span>
<span class="normal">27</span>
<span class="normal">28</span>
<span class="normal">29</span>
<span class="normal">30</span>
<span class="normal">31</span>
<span class="normal">32</span>
<span class="normal">33</span>
<span class="normal">34</span>
<span class="normal">35</span>
<span class="normal">36</span>
<span class="normal">37</span>
<span class="normal">38</span>
<span class="normal">39</span>
<span class="normal">40</span>
<span class="normal">41</span>
<span class="normal">42</span>
<span class="normal">43</span>
<span class="normal">44</span>
<span class="normal">45</span>
<span class="normal">46</span>
<span class="normal">47</span>
<span class="normal">48</span>
<span class="normal">49</span>
<span class="normal">50</span>
<span class="normal">51</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">class</span><span class="w"> </span><span class="nc">Pose</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    A lightweight container that groups `location` and `rotation` as a pose.</span>
<span class="sd">    &quot;&quot;&quot;</span>

    <span class="vm">__slots__</span> <span class="o">=</span> <span class="p">(</span><span class="s2">&quot;location&quot;</span><span class="p">,</span> <span class="s2">&quot;rotation&quot;</span><span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__init__</span><span class="p">(</span>
        <span class="bp">self</span><span class="p">,</span> <span class="n">location</span><span class="p">:</span> <span class="n">Vector3</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span> <span class="n">rotation</span><span class="p">:</span> <span class="n">Quaternion</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span>
    <span class="p">):</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">location</span> <span class="o">=</span> <span class="n">location</span> <span class="k">if</span> <span class="n">location</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span> <span class="k">else</span> <span class="n">Vector3</span><span class="p">(</span><span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">)</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">rotation</span> <span class="o">=</span> <span class="p">(</span>
            <span class="n">rotation</span> <span class="k">if</span> <span class="n">rotation</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span> <span class="k">else</span> <span class="n">Quaternion</span><span class="p">(</span><span class="mf">1.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">)</span>
        <span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__repr__</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">str</span><span class="p">:</span>
        <span class="k">return</span> <span class="sa">f</span><span class="s2">&quot;Pose(location=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="si">}</span><span class="s2">, rotation=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="si">}</span><span class="s2">)&quot;</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">copy</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Pose&quot;</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return a deep copy of this pose.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="n">Pose</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">),</span> <span class="n">Quaternion</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">))</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__eq__</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">other</span><span class="p">:</span> <span class="nb">object</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
        <span class="k">return</span> <span class="p">(</span>
            <span class="nb">isinstance</span><span class="p">(</span><span class="n">other</span><span class="p">,</span> <span class="n">Pose</span><span class="p">)</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">location</span> <span class="o">==</span> <span class="n">other</span><span class="o">.</span><span class="n">location</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">rotation</span> <span class="o">==</span> <span class="n">other</span><span class="o">.</span><span class="n">rotation</span>
        <span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">to_transform</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Convert this pose to a `Transform`.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">,</span> <span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">,</span> <span class="n">Vector3</span><span class="p">(</span><span class="mf">1.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">))</span>
</code></pre></div></td></tr></table></div>
              </details>



  <div class="doc doc-children">









<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.Pose.copy" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">copy</span>


<a href="#tongsim.math.geometry.type.Pose.copy" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">copy</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Pose" href="#tongsim.math.geometry.type.Pose">Pose</a></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return a deep copy of this pose.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">34</span>
<span class="normal">35</span>
<span class="normal">36</span>
<span class="normal">37</span>
<span class="normal">38</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">copy</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Pose&quot;</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return a deep copy of this pose.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="n">Pose</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">),</span> <span class="n">Quaternion</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">))</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.Pose.to_transform" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">to_transform</span>


<a href="#tongsim.math.geometry.type.Pose.to_transform" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">to_transform</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform" href="#tongsim.math.geometry.type.Transform">Transform</a></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Convert this pose to a <code>Transform</code>.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">47</span>
<span class="normal">48</span>
<span class="normal">49</span>
<span class="normal">50</span>
<span class="normal">51</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">to_transform</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert this pose to a `Transform`.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">,</span> <span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">,</span> <span class="n">Vector3</span><span class="p">(</span><span class="mf">1.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">))</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>



  </div>

    </div>

</div>

<div class="doc doc-object doc-class">



<h2 id="tongsim.math.geometry.type.Transform" class="doc doc-heading">
            <span class="doc doc-object-name doc-class-name">tongsim.math.geometry.type.Transform</span>


<a href="#tongsim.math.geometry.type.Transform" class="headerlink" title="Permanent link">&para;</a></h2>


    <div class="doc doc-contents first">


        <p>A spatial transform with <code>location</code>, <code>rotation</code>, and <code>scale</code>.</p>
<p>This structure is aligned with Unreal Engine's Transform concept.</p>







              <details class="quote">
                <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
                <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal"> 54</span>
<span class="normal"> 55</span>
<span class="normal"> 56</span>
<span class="normal"> 57</span>
<span class="normal"> 58</span>
<span class="normal"> 59</span>
<span class="normal"> 60</span>
<span class="normal"> 61</span>
<span class="normal"> 62</span>
<span class="normal"> 63</span>
<span class="normal"> 64</span>
<span class="normal"> 65</span>
<span class="normal"> 66</span>
<span class="normal"> 67</span>
<span class="normal"> 68</span>
<span class="normal"> 69</span>
<span class="normal"> 70</span>
<span class="normal"> 71</span>
<span class="normal"> 72</span>
<span class="normal"> 73</span>
<span class="normal"> 74</span>
<span class="normal"> 75</span>
<span class="normal"> 76</span>
<span class="normal"> 77</span>
<span class="normal"> 78</span>
<span class="normal"> 79</span>
<span class="normal"> 80</span>
<span class="normal"> 81</span>
<span class="normal"> 82</span>
<span class="normal"> 83</span>
<span class="normal"> 84</span>
<span class="normal"> 85</span>
<span class="normal"> 86</span>
<span class="normal"> 87</span>
<span class="normal"> 88</span>
<span class="normal"> 89</span>
<span class="normal"> 90</span>
<span class="normal"> 91</span>
<span class="normal"> 92</span>
<span class="normal"> 93</span>
<span class="normal"> 94</span>
<span class="normal"> 95</span>
<span class="normal"> 96</span>
<span class="normal"> 97</span>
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
<span class="normal">120</span>
<span class="normal">121</span>
<span class="normal">122</span>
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
<span class="normal">135</span>
<span class="normal">136</span>
<span class="normal">137</span>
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
<span class="normal">148</span>
<span class="normal">149</span>
<span class="normal">150</span>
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
<span class="normal">161</span>
<span class="normal">162</span>
<span class="normal">163</span>
<span class="normal">164</span>
<span class="normal">165</span>
<span class="normal">166</span>
<span class="normal">167</span>
<span class="normal">168</span>
<span class="normal">169</span>
<span class="normal">170</span>
<span class="normal">171</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">class</span><span class="w"> </span><span class="nc">Transform</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    A spatial transform with `location`, `rotation`, and `scale`.</span>

<span class="sd">    This structure is aligned with Unreal Engine&#39;s Transform concept.</span>
<span class="sd">    &quot;&quot;&quot;</span>

    <span class="vm">__slots__</span> <span class="o">=</span> <span class="p">(</span><span class="s2">&quot;location&quot;</span><span class="p">,</span> <span class="s2">&quot;rotation&quot;</span><span class="p">,</span> <span class="s2">&quot;scale&quot;</span><span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__init__</span><span class="p">(</span>
        <span class="bp">self</span><span class="p">,</span>
        <span class="n">location</span><span class="p">:</span> <span class="n">Vector3</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
        <span class="n">rotation</span><span class="p">:</span> <span class="n">Quaternion</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
        <span class="n">scale</span><span class="p">:</span> <span class="n">Vector3</span> <span class="o">|</span> <span class="kc">None</span> <span class="o">=</span> <span class="kc">None</span><span class="p">,</span>
    <span class="p">):</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">location</span> <span class="o">=</span> <span class="n">location</span> <span class="k">if</span> <span class="n">location</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span> <span class="k">else</span> <span class="n">Vector3</span><span class="p">(</span><span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">)</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">rotation</span> <span class="o">=</span> <span class="p">(</span>
            <span class="n">rotation</span> <span class="k">if</span> <span class="n">rotation</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span> <span class="k">else</span> <span class="n">Quaternion</span><span class="p">(</span><span class="mf">1.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">)</span>
        <span class="p">)</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">scale</span> <span class="o">=</span> <span class="n">scale</span> <span class="k">if</span> <span class="n">scale</span> <span class="ow">is</span> <span class="ow">not</span> <span class="kc">None</span> <span class="k">else</span> <span class="n">Vector3</span><span class="p">(</span><span class="mf">1.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__repr__</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">str</span><span class="p">:</span>
        <span class="k">return</span> <span class="p">(</span>
            <span class="sa">f</span><span class="s2">&quot;Transform(location=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="si">}</span><span class="s2">, &quot;</span>
            <span class="sa">f</span><span class="s2">&quot;rotation=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="si">}</span><span class="s2">, scale=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="si">}</span><span class="s2">)&quot;</span>
        <span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">copy</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return a deep copy of this transform.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span>
            <span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">),</span>
            <span class="n">Quaternion</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">),</span>
            <span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="p">),</span>
        <span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__eq__</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">other</span><span class="p">:</span> <span class="nb">object</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
        <span class="k">return</span> <span class="p">(</span>
            <span class="nb">isinstance</span><span class="p">(</span><span class="n">other</span><span class="p">,</span> <span class="n">Transform</span><span class="p">)</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">location</span> <span class="o">==</span> <span class="n">other</span><span class="o">.</span><span class="n">location</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">rotation</span> <span class="o">==</span> <span class="n">other</span><span class="o">.</span><span class="n">rotation</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span> <span class="o">==</span> <span class="n">other</span><span class="o">.</span><span class="n">scale</span>
        <span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__mul__</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">other</span><span class="p">:</span> <span class="s2">&quot;Transform&quot;</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Compose two transforms (right-multiplication) and return a new transform.</span>

<span class="sd">        This is equivalent to applying `other` first, then `self`.</span>

<span class="sd">        Args:</span>
<span class="sd">            other (Transform): The other transform to compose with.</span>

<span class="sd">        Returns:</span>
<span class="sd">            Transform: The composed transform.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">if</span> <span class="ow">not</span> <span class="nb">isinstance</span><span class="p">(</span><span class="n">other</span><span class="p">,</span> <span class="n">Transform</span><span class="p">):</span>
            <span class="k">return</span> <span class="bp">NotImplemented</span>

        <span class="c1"># Multiply transform matrices.</span>
        <span class="n">m</span> <span class="o">=</span> <span class="bp">self</span><span class="o">.</span><span class="n">to_matrix</span><span class="p">()</span> <span class="o">*</span> <span class="n">other</span><span class="o">.</span><span class="n">to_matrix</span><span class="p">()</span>
        <span class="c1"># print (m)</span>

        <span class="c1"># Extract translation from the matrix.</span>
        <span class="n">loc</span> <span class="o">=</span> <span class="n">Vector3</span><span class="p">(</span><span class="n">m</span><span class="p">[</span><span class="mi">3</span><span class="p">]</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">3</span><span class="p">]</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">3</span><span class="p">]</span><span class="o">.</span><span class="n">z</span><span class="p">)</span>

        <span class="c1"># Extract scale.</span>
        <span class="n">sx</span> <span class="o">=</span> <span class="n">_glm</span><span class="o">.</span><span class="n">length</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="n">m</span><span class="p">[</span><span class="mi">0</span><span class="p">]</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">0</span><span class="p">]</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">0</span><span class="p">]</span><span class="o">.</span><span class="n">z</span><span class="p">))</span>
        <span class="n">sy</span> <span class="o">=</span> <span class="n">_glm</span><span class="o">.</span><span class="n">length</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="n">m</span><span class="p">[</span><span class="mi">1</span><span class="p">]</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">1</span><span class="p">]</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">1</span><span class="p">]</span><span class="o">.</span><span class="n">z</span><span class="p">))</span>
        <span class="n">sz</span> <span class="o">=</span> <span class="n">_glm</span><span class="o">.</span><span class="n">length</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="n">m</span><span class="p">[</span><span class="mi">2</span><span class="p">]</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">2</span><span class="p">]</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">m</span><span class="p">[</span><span class="mi">2</span><span class="p">]</span><span class="o">.</span><span class="n">z</span><span class="p">))</span>
        <span class="n">scale</span> <span class="o">=</span> <span class="n">Vector3</span><span class="p">(</span><span class="n">sx</span><span class="p">,</span> <span class="n">sy</span><span class="p">,</span> <span class="n">sz</span><span class="p">)</span>

        <span class="c1"># Extract rotation (remove scale first).</span>
        <span class="n">rot_mat</span> <span class="o">=</span> <span class="n">Mat4</span><span class="p">(</span><span class="n">m</span><span class="p">)</span>
        <span class="n">rot_mat</span><span class="p">[</span><span class="mi">0</span><span class="p">]</span> <span class="o">/=</span> <span class="n">sx</span>
        <span class="n">rot_mat</span><span class="p">[</span><span class="mi">1</span><span class="p">]</span> <span class="o">/=</span> <span class="n">sy</span>
        <span class="n">rot_mat</span><span class="p">[</span><span class="mi">2</span><span class="p">]</span> <span class="o">/=</span> <span class="n">sz</span>
        <span class="n">rot</span> <span class="o">=</span> <span class="n">_glm</span><span class="o">.</span><span class="n">quat_cast</span><span class="p">(</span><span class="n">rot_mat</span><span class="p">)</span>

        <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span><span class="n">loc</span><span class="p">,</span> <span class="n">rot</span><span class="p">,</span> <span class="n">scale</span><span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">to_matrix</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Mat4</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return the 4x4 affine transformation matrix for this transform.</span>

<span class="sd">        The effective order is: scale → rotate → translate.</span>
<span class="sd">        &quot;&quot;&quot;</span>

        <span class="n">t</span> <span class="o">=</span> <span class="n">translate</span><span class="p">(</span><span class="n">Mat4</span><span class="p">(</span><span class="mf">1.0</span><span class="p">),</span> <span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">)</span>
        <span class="n">r</span> <span class="o">=</span> <span class="n">mat4_cast</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">)</span>
        <span class="n">s</span> <span class="o">=</span> <span class="n">glm_scale</span><span class="p">(</span><span class="n">Mat4</span><span class="p">(</span><span class="mf">1.0</span><span class="p">),</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="p">)</span>
        <span class="k">return</span> <span class="n">t</span> <span class="o">*</span> <span class="n">r</span> <span class="o">*</span> <span class="n">s</span>  <span class="c1"># Note the right-multiplication order.</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">transform_vector3</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">point</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Apply this transform to a 3D point and return the transformed result.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="n">m</span> <span class="o">=</span> <span class="bp">self</span><span class="o">.</span><span class="n">to_matrix</span><span class="p">()</span>
        <span class="n">p</span> <span class="o">=</span> <span class="n">m</span> <span class="o">*</span> <span class="n">_glm</span><span class="o">.</span><span class="n">vec4</span><span class="p">(</span><span class="n">point</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">)</span>  <span class="c1"># Use homogeneous coordinates.</span>
        <span class="k">return</span> <span class="n">Vector3</span><span class="p">(</span><span class="n">p</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">p</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">p</span><span class="o">.</span><span class="n">z</span><span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">inverse</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return the inverse of this transform.</span>

<span class="sd">        Note: invert scale first, then rotation, then translation.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">if</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">x</span> <span class="o">==</span> <span class="mi">0</span> <span class="ow">or</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">y</span> <span class="o">==</span> <span class="mi">0</span> <span class="ow">or</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">z</span> <span class="o">==</span> <span class="mi">0</span><span class="p">:</span>
            <span class="k">raise</span> <span class="ne">ValueError</span><span class="p">(</span><span class="sa">f</span><span class="s2">&quot;Cannot invert Transform with zero scale: </span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="si">}</span><span class="s2">&quot;</span><span class="p">)</span>
        <span class="n">inv_scale</span> <span class="o">=</span> <span class="n">Vector3</span><span class="p">(</span>
            <span class="mf">1.0</span> <span class="o">/</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">x</span><span class="p">,</span>
            <span class="mf">1.0</span> <span class="o">/</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">y</span><span class="p">,</span>
            <span class="mf">1.0</span> <span class="o">/</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">z</span><span class="p">,</span>
        <span class="p">)</span>
        <span class="n">inv_rot</span> <span class="o">=</span> <span class="n">_glm</span><span class="o">.</span><span class="n">inverse</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">)</span>
        <span class="n">inv_loc</span> <span class="o">=</span> <span class="o">-</span><span class="p">(</span><span class="n">inv_rot</span> <span class="o">*</span> <span class="p">(</span><span class="n">inv_scale</span> <span class="o">*</span> <span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">))</span>
        <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span><span class="n">inv_loc</span><span class="p">,</span> <span class="n">inv_rot</span><span class="p">,</span> <span class="n">inv_scale</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
              </details>



  <div class="doc doc-children">









<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.Transform.copy" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">copy</span>


<a href="#tongsim.math.geometry.type.Transform.copy" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">copy</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform" href="#tongsim.math.geometry.type.Transform">Transform</a></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return a deep copy of this transform.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">81</span>
<span class="normal">82</span>
<span class="normal">83</span>
<span class="normal">84</span>
<span class="normal">85</span>
<span class="normal">86</span>
<span class="normal">87</span>
<span class="normal">88</span>
<span class="normal">89</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">copy</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return a deep copy of this transform.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span>
        <span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">),</span>
        <span class="n">Quaternion</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">),</span>
        <span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="p">),</span>
    <span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.Transform.to_matrix" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">to_matrix</span>


<a href="#tongsim.math.geometry.type.Transform.to_matrix" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">to_matrix</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><span title="pyglm.glm.mat4">mat4</span></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return the 4x4 affine transformation matrix for this transform.</p>
<p>The effective order is: scale → rotate → translate.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">136</span>
<span class="normal">137</span>
<span class="normal">138</span>
<span class="normal">139</span>
<span class="normal">140</span>
<span class="normal">141</span>
<span class="normal">142</span>
<span class="normal">143</span>
<span class="normal">144</span>
<span class="normal">145</span>
<span class="normal">146</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">to_matrix</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Mat4</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return the 4x4 affine transformation matrix for this transform.</span>

<span class="sd">    The effective order is: scale → rotate → translate.</span>
<span class="sd">    &quot;&quot;&quot;</span>

    <span class="n">t</span> <span class="o">=</span> <span class="n">translate</span><span class="p">(</span><span class="n">Mat4</span><span class="p">(</span><span class="mf">1.0</span><span class="p">),</span> <span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">)</span>
    <span class="n">r</span> <span class="o">=</span> <span class="n">mat4_cast</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">)</span>
    <span class="n">s</span> <span class="o">=</span> <span class="n">glm_scale</span><span class="p">(</span><span class="n">Mat4</span><span class="p">(</span><span class="mf">1.0</span><span class="p">),</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">t</span> <span class="o">*</span> <span class="n">r</span> <span class="o">*</span> <span class="n">s</span>  <span class="c1"># Note the right-multiplication order.</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.Transform.transform_vector3" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">transform_vector3</span>


<a href="#tongsim.math.geometry.type.Transform.transform_vector3" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">transform_vector3</span><span class="p">(</span><span class="n">point</span><span class="p">:</span> <span class="n"><span title="pyglm.glm.vec3">vec3</span></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="pyglm.glm.vec3">vec3</span></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Apply this transform to a 3D point and return the transformed result.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">148</span>
<span class="normal">149</span>
<span class="normal">150</span>
<span class="normal">151</span>
<span class="normal">152</span>
<span class="normal">153</span>
<span class="normal">154</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">transform_vector3</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">point</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Apply this transform to a 3D point and return the transformed result.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">m</span> <span class="o">=</span> <span class="bp">self</span><span class="o">.</span><span class="n">to_matrix</span><span class="p">()</span>
    <span class="n">p</span> <span class="o">=</span> <span class="n">m</span> <span class="o">*</span> <span class="n">_glm</span><span class="o">.</span><span class="n">vec4</span><span class="p">(</span><span class="n">point</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">)</span>  <span class="c1"># Use homogeneous coordinates.</span>
    <span class="k">return</span> <span class="n">Vector3</span><span class="p">(</span><span class="n">p</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">p</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">p</span><span class="o">.</span><span class="n">z</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.Transform.inverse" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">inverse</span>


<a href="#tongsim.math.geometry.type.Transform.inverse" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">inverse</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.Transform" href="#tongsim.math.geometry.type.Transform">Transform</a></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return the inverse of this transform.</p>
<p>Note: invert scale first, then rotation, then translation.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">156</span>
<span class="normal">157</span>
<span class="normal">158</span>
<span class="normal">159</span>
<span class="normal">160</span>
<span class="normal">161</span>
<span class="normal">162</span>
<span class="normal">163</span>
<span class="normal">164</span>
<span class="normal">165</span>
<span class="normal">166</span>
<span class="normal">167</span>
<span class="normal">168</span>
<span class="normal">169</span>
<span class="normal">170</span>
<span class="normal">171</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">inverse</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;Transform&quot;</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return the inverse of this transform.</span>

<span class="sd">    Note: invert scale first, then rotation, then translation.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">if</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">x</span> <span class="o">==</span> <span class="mi">0</span> <span class="ow">or</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">y</span> <span class="o">==</span> <span class="mi">0</span> <span class="ow">or</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">z</span> <span class="o">==</span> <span class="mi">0</span><span class="p">:</span>
        <span class="k">raise</span> <span class="ne">ValueError</span><span class="p">(</span><span class="sa">f</span><span class="s2">&quot;Cannot invert Transform with zero scale: </span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="si">}</span><span class="s2">&quot;</span><span class="p">)</span>
    <span class="n">inv_scale</span> <span class="o">=</span> <span class="n">Vector3</span><span class="p">(</span>
        <span class="mf">1.0</span> <span class="o">/</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">x</span><span class="p">,</span>
        <span class="mf">1.0</span> <span class="o">/</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">y</span><span class="p">,</span>
        <span class="mf">1.0</span> <span class="o">/</span> <span class="bp">self</span><span class="o">.</span><span class="n">scale</span><span class="o">.</span><span class="n">z</span><span class="p">,</span>
    <span class="p">)</span>
    <span class="n">inv_rot</span> <span class="o">=</span> <span class="n">_glm</span><span class="o">.</span><span class="n">inverse</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">rotation</span><span class="p">)</span>
    <span class="n">inv_loc</span> <span class="o">=</span> <span class="o">-</span><span class="p">(</span><span class="n">inv_rot</span> <span class="o">*</span> <span class="p">(</span><span class="n">inv_scale</span> <span class="o">*</span> <span class="bp">self</span><span class="o">.</span><span class="n">location</span><span class="p">))</span>
    <span class="k">return</span> <span class="n">Transform</span><span class="p">(</span><span class="n">inv_loc</span><span class="p">,</span> <span class="n">inv_rot</span><span class="p">,</span> <span class="n">inv_scale</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>



  </div>

    </div>

</div>

<div class="doc doc-object doc-class">



<h2 id="tongsim.math.geometry.type.AABB" class="doc doc-heading">
            <span class="doc doc-object-name doc-class-name">tongsim.math.geometry.type.AABB</span>


<a href="#tongsim.math.geometry.type.AABB" class="headerlink" title="Permanent link">&para;</a></h2>


    <div class="doc doc-contents first">


        <p>Axis-Aligned Bounding Box (AABB) in 3D space.</p>


<p><span class="doc-section-title">Attributes:</span></p>
    <table>
      <thead>
        <tr>
          <th>Name</th>
          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
            <td><code><span title="tongsim.math.geometry.type.AABB.min">min</span></code></td>
            <td>
                  <code><span title="pyglm.glm.vec3">vec3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Minimum corner (smallest x, y, z).</p>
              </div>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td><code><span title="tongsim.math.geometry.type.AABB.max">max</span></code></td>
            <td>
                  <code><span title="pyglm.glm.vec3">vec3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Maximum corner (largest x, y, z).</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>







              <details class="quote">
                <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
                <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">174</span>
<span class="normal">175</span>
<span class="normal">176</span>
<span class="normal">177</span>
<span class="normal">178</span>
<span class="normal">179</span>
<span class="normal">180</span>
<span class="normal">181</span>
<span class="normal">182</span>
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
<span class="normal">224</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">class</span><span class="w"> </span><span class="nc">AABB</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Axis-Aligned Bounding Box (AABB) in 3D space.</span>

<span class="sd">    Attributes:</span>
<span class="sd">        min (Vector3): Minimum corner (smallest x, y, z).</span>
<span class="sd">        max (Vector3): Maximum corner (largest x, y, z).</span>
<span class="sd">    &quot;&quot;&quot;</span>

    <span class="vm">__slots__</span> <span class="o">=</span> <span class="p">(</span><span class="s2">&quot;max&quot;</span><span class="p">,</span> <span class="s2">&quot;min&quot;</span><span class="p">)</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__init__</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="nb">min</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span> <span class="nb">max</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">):</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">min</span> <span class="o">=</span> <span class="nb">min</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">max</span> <span class="o">=</span> <span class="nb">max</span>

    <span class="k">def</span><span class="w"> </span><span class="fm">__repr__</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">str</span><span class="p">:</span>
        <span class="k">return</span> <span class="sa">f</span><span class="s2">&quot;AABB(min=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="si">}</span><span class="s2">, max=</span><span class="si">{</span><span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="si">}</span><span class="s2">)&quot;</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">deepcopy</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;AABB&quot;</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return a deep copy of this AABB.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="n">AABB</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="p">),</span> <span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="p">))</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">center</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return the center point of the AABB.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">min</span> <span class="o">+</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="p">)</span> <span class="o">*</span> <span class="mf">0.5</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">extent</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Return the size of the AABB (width, height, depth).</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span> <span class="o">-</span> <span class="bp">self</span><span class="o">.</span><span class="n">min</span>

    <span class="k">def</span><span class="w"> </span><span class="nf">contains_point</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">point</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">        </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">        Check whether a point lies inside the AABB.</span>

<span class="sd">        Args:</span>
<span class="sd">            point (Vector3): The point to test.</span>

<span class="sd">        Returns:</span>
<span class="sd">            bool: True if the point is inside; otherwise False.</span>
<span class="sd">        &quot;&quot;&quot;</span>
        <span class="k">return</span> <span class="p">(</span>
            <span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="o">.</span><span class="n">x</span> <span class="o">&lt;=</span> <span class="n">point</span><span class="o">.</span><span class="n">x</span> <span class="o">&lt;=</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="o">.</span><span class="n">x</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="o">.</span><span class="n">y</span> <span class="o">&lt;=</span> <span class="n">point</span><span class="o">.</span><span class="n">y</span> <span class="o">&lt;=</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="o">.</span><span class="n">y</span>
            <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="o">.</span><span class="n">z</span> <span class="o">&lt;=</span> <span class="n">point</span><span class="o">.</span><span class="n">z</span> <span class="o">&lt;=</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="o">.</span><span class="n">z</span>
        <span class="p">)</span>
</code></pre></div></td></tr></table></div>
              </details>



  <div class="doc doc-children">









<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.AABB.deepcopy" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">deepcopy</span>


<a href="#tongsim.math.geometry.type.AABB.deepcopy" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">deepcopy</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><a class="autorefs autorefs-internal" title="tongsim.math.geometry.type.AABB" href="#tongsim.math.geometry.type.AABB">AABB</a></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return a deep copy of this AABB.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">192</span>
<span class="normal">193</span>
<span class="normal">194</span>
<span class="normal">195</span>
<span class="normal">196</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">deepcopy</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="s2">&quot;AABB&quot;</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return a deep copy of this AABB.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="n">AABB</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="p">),</span> <span class="n">Vector3</span><span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="p">))</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.AABB.center" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">center</span>


<a href="#tongsim.math.geometry.type.AABB.center" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">center</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><span title="pyglm.glm.vec3">vec3</span></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return the center point of the AABB.</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">198</span>
<span class="normal">199</span>
<span class="normal">200</span>
<span class="normal">201</span>
<span class="normal">202</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">center</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return the center point of the AABB.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="p">(</span><span class="bp">self</span><span class="o">.</span><span class="n">min</span> <span class="o">+</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="p">)</span> <span class="o">*</span> <span class="mf">0.5</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.AABB.extent" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">extent</span>


<a href="#tongsim.math.geometry.type.AABB.extent" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">extent</span><span class="p">()</span> <span class="o">-&gt;</span> <span class="n"><span title="pyglm.glm.vec3">vec3</span></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Return the size of the AABB (width, height, depth).</p>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">204</span>
<span class="normal">205</span>
<span class="normal">206</span>
<span class="normal">207</span>
<span class="normal">208</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">extent</span><span class="p">(</span><span class="bp">self</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Return the size of the AABB (width, height, depth).</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span> <span class="o">-</span> <span class="bp">self</span><span class="o">.</span><span class="n">min</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h3 id="tongsim.math.geometry.type.AABB.contains_point" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">contains_point</span>


<a href="#tongsim.math.geometry.type.AABB.contains_point" class="headerlink" title="Permanent link">&para;</a></h3>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">contains_point</span><span class="p">(</span><span class="n">point</span><span class="p">:</span> <span class="n"><span title="pyglm.glm.vec3">vec3</span></span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="bool">bool</span></span>
</code></pre></div>

    <div class="doc doc-contents ">

        <p>Check whether a point lies inside the AABB.</p>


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
                <code>point</code>
            </td>
            <td>
                  <code><span title="pyglm.glm.vec3">vec3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>The point to test.</p>
              </div>
            </td>
            <td>
                <em>required</em>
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
<td><code>bool</code></td>            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>True if the point is inside; otherwise False.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\type.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">210</span>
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
<span class="normal">224</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">contains_point</span><span class="p">(</span><span class="bp">self</span><span class="p">,</span> <span class="n">point</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">bool</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Check whether a point lies inside the AABB.</span>

<span class="sd">    Args:</span>
<span class="sd">        point (Vector3): The point to test.</span>

<span class="sd">    Returns:</span>
<span class="sd">        bool: True if the point is inside; otherwise False.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">return</span> <span class="p">(</span>
        <span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="o">.</span><span class="n">x</span> <span class="o">&lt;=</span> <span class="n">point</span><span class="o">.</span><span class="n">x</span> <span class="o">&lt;=</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="o">.</span><span class="n">x</span>
        <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="o">.</span><span class="n">y</span> <span class="o">&lt;=</span> <span class="n">point</span><span class="o">.</span><span class="n">y</span> <span class="o">&lt;=</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="o">.</span><span class="n">y</span>
        <span class="ow">and</span> <span class="bp">self</span><span class="o">.</span><span class="n">min</span><span class="o">.</span><span class="n">z</span> <span class="o">&lt;=</span> <span class="n">point</span><span class="o">.</span><span class="n">z</span> <span class="o">&lt;=</span> <span class="bp">self</span><span class="o">.</span><span class="n">max</span><span class="o">.</span><span class="n">z</span>
    <span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>



  </div>

    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.math.geometry.geometry.degrees_to_radians" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.math.geometry.geometry.degrees_to_radians</span>


<a href="#tongsim.math.geometry.geometry.degrees_to_radians" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">degrees_to_radians</span><span class="p">(</span>
    <span class="n">value</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">|</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="float">float</span></span> <span class="o">|</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Convert degrees to radians.</p>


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
                <code>value</code>
            </td>
            <td>
                  <code><span title="float">float</span> | <span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>A scalar degree value or a degree-based <code>Vector3</code>.</p>
              </div>
            </td>
            <td>
                <em>required</em>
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
                  <code><span title="float">float</span> | <span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>float | Vector3: The value converted to radians.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\geometry.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">32</span>
<span class="normal">33</span>
<span class="normal">34</span>
<span class="normal">35</span>
<span class="normal">36</span>
<span class="normal">37</span>
<span class="normal">38</span>
<span class="normal">39</span>
<span class="normal">40</span>
<span class="normal">41</span>
<span class="normal">42</span>
<span class="normal">43</span>
<span class="normal">44</span>
<span class="normal">45</span>
<span class="normal">46</span>
<span class="normal">47</span>
<span class="normal">48</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">degrees_to_radians</span><span class="p">(</span><span class="n">value</span><span class="p">:</span> <span class="nb">float</span> <span class="o">|</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">float</span> <span class="o">|</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert degrees to radians.</span>

<span class="sd">    Args:</span>
<span class="sd">        value (float | Vector3): A scalar degree value or a degree-based `Vector3`.</span>

<span class="sd">    Returns:</span>
<span class="sd">        float | Vector3: The value converted to radians.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">if</span> <span class="nb">isinstance</span><span class="p">(</span><span class="n">value</span><span class="p">,</span> <span class="n">Vector3</span><span class="p">):</span>
        <span class="k">return</span> <span class="n">Vector3</span><span class="p">(</span>
            <span class="n">math</span><span class="o">.</span><span class="n">radians</span><span class="p">(</span><span class="n">value</span><span class="o">.</span><span class="n">x</span><span class="p">),</span>
            <span class="n">math</span><span class="o">.</span><span class="n">radians</span><span class="p">(</span><span class="n">value</span><span class="o">.</span><span class="n">y</span><span class="p">),</span>
            <span class="n">math</span><span class="o">.</span><span class="n">radians</span><span class="p">(</span><span class="n">value</span><span class="o">.</span><span class="n">z</span><span class="p">),</span>
        <span class="p">)</span>
    <span class="k">return</span> <span class="n">math</span><span class="o">.</span><span class="n">radians</span><span class="p">(</span><span class="n">value</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.math.geometry.geometry.radians_to_degrees" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.math.geometry.geometry.radians_to_degrees</span>


<a href="#tongsim.math.geometry.geometry.radians_to_degrees" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">radians_to_degrees</span><span class="p">(</span>
    <span class="n">value</span><span class="p">:</span> <span class="n"><span title="float">float</span></span> <span class="o">|</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span><span class="p">,</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="float">float</span></span> <span class="o">|</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Convert radians to degrees.</p>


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
                <code>value</code>
            </td>
            <td>
                  <code><span title="float">float</span> | <span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>A scalar radian value or a radian-based <code>Vector3</code>.</p>
              </div>
            </td>
            <td>
                <em>required</em>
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
                  <code><span title="float">float</span> | <span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>float | Vector3: The value converted to degrees.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\geometry.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">51</span>
<span class="normal">52</span>
<span class="normal">53</span>
<span class="normal">54</span>
<span class="normal">55</span>
<span class="normal">56</span>
<span class="normal">57</span>
<span class="normal">58</span>
<span class="normal">59</span>
<span class="normal">60</span>
<span class="normal">61</span>
<span class="normal">62</span>
<span class="normal">63</span>
<span class="normal">64</span>
<span class="normal">65</span>
<span class="normal">66</span>
<span class="normal">67</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">radians_to_degrees</span><span class="p">(</span><span class="n">value</span><span class="p">:</span> <span class="nb">float</span> <span class="o">|</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="nb">float</span> <span class="o">|</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert radians to degrees.</span>

<span class="sd">    Args:</span>
<span class="sd">        value (float | Vector3): A scalar radian value or a radian-based `Vector3`.</span>

<span class="sd">    Returns:</span>
<span class="sd">        float | Vector3: The value converted to degrees.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">if</span> <span class="nb">isinstance</span><span class="p">(</span><span class="n">value</span><span class="p">,</span> <span class="n">Vector3</span><span class="p">):</span>
        <span class="k">return</span> <span class="n">Vector3</span><span class="p">(</span>
            <span class="n">math</span><span class="o">.</span><span class="n">degrees</span><span class="p">(</span><span class="n">value</span><span class="o">.</span><span class="n">x</span><span class="p">),</span>
            <span class="n">math</span><span class="o">.</span><span class="n">degrees</span><span class="p">(</span><span class="n">value</span><span class="o">.</span><span class="n">y</span><span class="p">),</span>
            <span class="n">math</span><span class="o">.</span><span class="n">degrees</span><span class="p">(</span><span class="n">value</span><span class="o">.</span><span class="n">z</span><span class="p">),</span>
        <span class="p">)</span>
    <span class="k">return</span> <span class="n">math</span><span class="o">.</span><span class="n">degrees</span><span class="p">(</span><span class="n">value</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.math.geometry.geometry.euler_to_quaternion" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.math.geometry.geometry.euler_to_quaternion</span>


<a href="#tongsim.math.geometry.geometry.euler_to_quaternion" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">euler_to_quaternion</span><span class="p">(</span>
    <span class="n">euler</span><span class="p">:</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span><span class="p">,</span> <span class="n">is_degree</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">False</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="tongsim.math.geometry.type.Quaternion">Quaternion</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Convert Euler angles (roll, pitch, yaw) to a quaternion.</p>
<p>Uses Unreal Engine's ZYX rotation order:
- roll: rotate around X axis
- pitch: rotate around Y axis
- yaw: rotate around Z axis</p>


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
                <code>euler</code>
            </td>
            <td>
                  <code><span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Euler angles in (roll, pitch, yaw).</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>is_degree</code>
            </td>
            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Whether the input is in degrees. Defaults to False (radians).</p>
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
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>Quaternion</code></td>            <td>
                  <code><span title="tongsim.math.geometry.type.Quaternion">Quaternion</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>The corresponding rotation quaternion.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\geometry.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal"> 70</span>
<span class="normal"> 71</span>
<span class="normal"> 72</span>
<span class="normal"> 73</span>
<span class="normal"> 74</span>
<span class="normal"> 75</span>
<span class="normal"> 76</span>
<span class="normal"> 77</span>
<span class="normal"> 78</span>
<span class="normal"> 79</span>
<span class="normal"> 80</span>
<span class="normal"> 81</span>
<span class="normal"> 82</span>
<span class="normal"> 83</span>
<span class="normal"> 84</span>
<span class="normal"> 85</span>
<span class="normal"> 86</span>
<span class="normal"> 87</span>
<span class="normal"> 88</span>
<span class="normal"> 89</span>
<span class="normal"> 90</span>
<span class="normal"> 91</span>
<span class="normal"> 92</span>
<span class="normal"> 93</span>
<span class="normal"> 94</span>
<span class="normal"> 95</span>
<span class="normal"> 96</span>
<span class="normal"> 97</span>
<span class="normal"> 98</span>
<span class="normal"> 99</span>
<span class="normal">100</span>
<span class="normal">101</span>
<span class="normal">102</span>
<span class="normal">103</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">euler_to_quaternion</span><span class="p">(</span><span class="n">euler</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span> <span class="n">is_degree</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">False</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Quaternion</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert Euler angles (roll, pitch, yaw) to a quaternion.</span>

<span class="sd">    Uses Unreal Engine&#39;s ZYX rotation order:</span>
<span class="sd">    - roll: rotate around X axis</span>
<span class="sd">    - pitch: rotate around Y axis</span>
<span class="sd">    - yaw: rotate around Z axis</span>

<span class="sd">    Args:</span>
<span class="sd">        euler (Vector3): Euler angles in (roll, pitch, yaw).</span>
<span class="sd">        is_degree (bool): Whether the input is in degrees. Defaults to False (radians).</span>

<span class="sd">    Returns:</span>
<span class="sd">        Quaternion: The corresponding rotation quaternion.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="k">if</span> <span class="n">is_degree</span><span class="p">:</span>
        <span class="n">euler</span> <span class="o">=</span> <span class="n">degrees_to_radians</span><span class="p">(</span><span class="n">euler</span><span class="p">)</span>

    <span class="n">roll</span><span class="p">,</span> <span class="n">pitch</span><span class="p">,</span> <span class="n">yaw</span> <span class="o">=</span> <span class="n">euler</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">euler</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">euler</span><span class="o">.</span><span class="n">z</span>

    <span class="n">cy</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">cos</span><span class="p">(</span><span class="n">yaw</span> <span class="o">*</span> <span class="mf">0.5</span><span class="p">)</span>
    <span class="n">sy</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sin</span><span class="p">(</span><span class="n">yaw</span> <span class="o">*</span> <span class="mf">0.5</span><span class="p">)</span>
    <span class="n">cp</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">cos</span><span class="p">(</span><span class="n">pitch</span> <span class="o">*</span> <span class="mf">0.5</span><span class="p">)</span>
    <span class="n">sp</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sin</span><span class="p">(</span><span class="n">pitch</span> <span class="o">*</span> <span class="mf">0.5</span><span class="p">)</span>
    <span class="n">cr</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">cos</span><span class="p">(</span><span class="n">roll</span> <span class="o">*</span> <span class="mf">0.5</span><span class="p">)</span>
    <span class="n">sr</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sin</span><span class="p">(</span><span class="n">roll</span> <span class="o">*</span> <span class="mf">0.5</span><span class="p">)</span>

    <span class="n">w</span> <span class="o">=</span> <span class="n">cr</span> <span class="o">*</span> <span class="n">cp</span> <span class="o">*</span> <span class="n">cy</span> <span class="o">+</span> <span class="n">sr</span> <span class="o">*</span> <span class="n">sp</span> <span class="o">*</span> <span class="n">sy</span>
    <span class="n">x</span> <span class="o">=</span> <span class="n">sr</span> <span class="o">*</span> <span class="n">cp</span> <span class="o">*</span> <span class="n">cy</span> <span class="o">-</span> <span class="n">cr</span> <span class="o">*</span> <span class="n">sp</span> <span class="o">*</span> <span class="n">sy</span>
    <span class="n">y</span> <span class="o">=</span> <span class="n">cr</span> <span class="o">*</span> <span class="n">sp</span> <span class="o">*</span> <span class="n">cy</span> <span class="o">+</span> <span class="n">sr</span> <span class="o">*</span> <span class="n">cp</span> <span class="o">*</span> <span class="n">sy</span>
    <span class="n">z</span> <span class="o">=</span> <span class="n">cr</span> <span class="o">*</span> <span class="n">cp</span> <span class="o">*</span> <span class="n">sy</span> <span class="o">-</span> <span class="n">sr</span> <span class="o">*</span> <span class="n">sp</span> <span class="o">*</span> <span class="n">cy</span>

    <span class="k">return</span> <span class="n">Quaternion</span><span class="p">(</span><span class="n">w</span><span class="p">,</span> <span class="n">x</span><span class="p">,</span> <span class="n">y</span><span class="p">,</span> <span class="n">z</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.math.geometry.geometry.quaternion_to_euler" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.math.geometry.geometry.quaternion_to_euler</span>


<a href="#tongsim.math.geometry.geometry.quaternion_to_euler" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">quaternion_to_euler</span><span class="p">(</span>
    <span class="n">q</span><span class="p">:</span> <span class="n"><span title="tongsim.math.geometry.type.Quaternion">Quaternion</span></span><span class="p">,</span> <span class="n">is_degree</span><span class="p">:</span> <span class="n"><span title="bool">bool</span></span> <span class="o">=</span> <span class="kc">False</span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Convert a quaternion to Euler angles (roll, pitch, yaw).</p>
<p>Uses Unreal Engine's coordinate convention and ZYX rotation order:
- Roll (X): rotate around X axis
- Pitch (Y): rotate around Y axis
- Yaw (Z): rotate around Z axis</p>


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
                <code>q</code>
            </td>
            <td>
                  <code><span title="tongsim.math.geometry.type.Quaternion">Quaternion</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Input quaternion.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>is_degree</code>
            </td>
            <td>
                  <code><span title="bool">bool</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Whether to return degrees. Defaults to False (radians).</p>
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
<th>Name</th>          <th>Type</th>
          <th>Description</th>
        </tr>
      </thead>
      <tbody>
          <tr class="doc-section-item">
<td><code>Vector3</code></td>            <td>
                  <code><span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Euler angles in (roll, pitch, yaw).</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\geometry.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">106</span>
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
<span class="normal">120</span>
<span class="normal">121</span>
<span class="normal">122</span>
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
<span class="normal">135</span>
<span class="normal">136</span>
<span class="normal">137</span>
<span class="normal">138</span>
<span class="normal">139</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">quaternion_to_euler</span><span class="p">(</span><span class="n">q</span><span class="p">:</span> <span class="n">Quaternion</span><span class="p">,</span> <span class="n">is_degree</span><span class="p">:</span> <span class="nb">bool</span> <span class="o">=</span> <span class="kc">False</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Vector3</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Convert a quaternion to Euler angles (roll, pitch, yaw).</span>

<span class="sd">    Uses Unreal Engine&#39;s coordinate convention and ZYX rotation order:</span>
<span class="sd">    - Roll (X): rotate around X axis</span>
<span class="sd">    - Pitch (Y): rotate around Y axis</span>
<span class="sd">    - Yaw (Z): rotate around Z axis</span>

<span class="sd">    Args:</span>
<span class="sd">        q (Quaternion): Input quaternion.</span>
<span class="sd">        is_degree (bool): Whether to return degrees. Defaults to False (radians).</span>

<span class="sd">    Returns:</span>
<span class="sd">        Vector3: Euler angles in (roll, pitch, yaw).</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">w</span><span class="p">,</span> <span class="n">x</span><span class="p">,</span> <span class="n">y</span><span class="p">,</span> <span class="n">z</span> <span class="o">=</span> <span class="n">q</span><span class="o">.</span><span class="n">w</span><span class="p">,</span> <span class="n">q</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">q</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">q</span><span class="o">.</span><span class="n">z</span>

    <span class="c1"># pitch (Y axis)</span>
    <span class="n">sinp</span> <span class="o">=</span> <span class="mf">2.0</span> <span class="o">*</span> <span class="p">(</span><span class="n">w</span> <span class="o">*</span> <span class="n">y</span> <span class="o">-</span> <span class="n">z</span> <span class="o">*</span> <span class="n">x</span><span class="p">)</span>
    <span class="n">pitch</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">copysign</span><span class="p">(</span><span class="n">math</span><span class="o">.</span><span class="n">pi</span> <span class="o">/</span> <span class="mi">2</span><span class="p">,</span> <span class="n">sinp</span><span class="p">)</span> <span class="k">if</span> <span class="nb">abs</span><span class="p">(</span><span class="n">sinp</span><span class="p">)</span> <span class="o">&gt;=</span> <span class="mi">1</span> <span class="k">else</span> <span class="n">math</span><span class="o">.</span><span class="n">asin</span><span class="p">(</span><span class="n">sinp</span><span class="p">)</span>

    <span class="c1"># yaw (Z axis)</span>
    <span class="n">siny_cosp</span> <span class="o">=</span> <span class="mf">2.0</span> <span class="o">*</span> <span class="p">(</span><span class="n">w</span> <span class="o">*</span> <span class="n">z</span> <span class="o">+</span> <span class="n">x</span> <span class="o">*</span> <span class="n">y</span><span class="p">)</span>
    <span class="n">cosy_cosp</span> <span class="o">=</span> <span class="mf">1.0</span> <span class="o">-</span> <span class="mf">2.0</span> <span class="o">*</span> <span class="p">(</span><span class="n">y</span> <span class="o">*</span> <span class="n">y</span> <span class="o">+</span> <span class="n">z</span> <span class="o">*</span> <span class="n">z</span><span class="p">)</span>
    <span class="n">yaw</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">atan2</span><span class="p">(</span><span class="n">siny_cosp</span><span class="p">,</span> <span class="n">cosy_cosp</span><span class="p">)</span>

    <span class="c1"># roll (X axis)</span>
    <span class="n">sinr_cosp</span> <span class="o">=</span> <span class="mf">2.0</span> <span class="o">*</span> <span class="p">(</span><span class="n">w</span> <span class="o">*</span> <span class="n">x</span> <span class="o">+</span> <span class="n">y</span> <span class="o">*</span> <span class="n">z</span><span class="p">)</span>
    <span class="n">cosr_cosp</span> <span class="o">=</span> <span class="mf">1.0</span> <span class="o">-</span> <span class="mf">2.0</span> <span class="o">*</span> <span class="p">(</span><span class="n">x</span> <span class="o">*</span> <span class="n">x</span> <span class="o">+</span> <span class="n">y</span> <span class="o">*</span> <span class="n">y</span><span class="p">)</span>
    <span class="n">roll</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">atan2</span><span class="p">(</span><span class="n">sinr_cosp</span><span class="p">,</span> <span class="n">cosr_cosp</span><span class="p">)</span>

    <span class="n">result</span> <span class="o">=</span> <span class="n">Vector3</span><span class="p">(</span><span class="n">roll</span><span class="p">,</span> <span class="n">pitch</span><span class="p">,</span> <span class="n">yaw</span><span class="p">)</span>
    <span class="k">return</span> <span class="n">radians_to_degrees</span><span class="p">(</span><span class="n">result</span><span class="p">)</span> <span class="k">if</span> <span class="n">is_degree</span> <span class="k">else</span> <span class="n">result</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-function">


<h2 id="tongsim.math.geometry.geometry.calc_camera_look_at_rotation" class="doc doc-heading">
            <span class="doc doc-object-name doc-function-name">tongsim.math.geometry.geometry.calc_camera_look_at_rotation</span>


<a href="#tongsim.math.geometry.geometry.calc_camera_look_at_rotation" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="nf">calc_camera_look_at_rotation</span><span class="p">(</span>
    <span class="n">pos</span><span class="p">:</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span><span class="p">,</span> <span class="n">target</span><span class="p">:</span> <span class="n"><span title="tongsim.math.geometry.type.Vector3">Vector3</span></span>
<span class="p">)</span> <span class="o">-&gt;</span> <span class="n"><span title="tongsim.math.geometry.type.Quaternion">Quaternion</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

        <p>Compute the camera rotation quaternion required to look from <code>pos</code> to <code>target</code>.</p>
<p>Assumes the camera's local forward is +X and the world up is +Z.</p>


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
                <code>pos</code>
            </td>
            <td>
                  <code><span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Camera position.</p>
              </div>
            </td>
            <td>
                <em>required</em>
            </td>
          </tr>
          <tr class="doc-section-item">
            <td>
                <code>target</code>
            </td>
            <td>
                  <code><span title="tongsim.math.geometry.type.Vector3">Vector3</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>Target position.</p>
              </div>
            </td>
            <td>
                <em>required</em>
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
<td><code>Quaternion</code></td>            <td>
                  <code><span title="tongsim.math.geometry.type.Quaternion">Quaternion</span></code>
            </td>
            <td>
              <div class="doc-md-description">
                <p>The rotation that makes the camera look at the target.</p>
              </div>
            </td>
          </tr>
      </tbody>
    </table>


            <details class="quote">
              <summary>Source code in <code>src\tongsim\math\geometry\geometry.py</code></summary>
              <div class="language-python highlight"><table class="highlighttable"><tr><td class="linenos"><div class="linenodiv"><pre><span></span><span class="normal">142</span>
<span class="normal">143</span>
<span class="normal">144</span>
<span class="normal">145</span>
<span class="normal">146</span>
<span class="normal">147</span>
<span class="normal">148</span>
<span class="normal">149</span>
<span class="normal">150</span>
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
<span class="normal">161</span>
<span class="normal">162</span>
<span class="normal">163</span>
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
<span class="normal">180</span>
<span class="normal">181</span>
<span class="normal">182</span>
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
<span class="normal">200</span></pre></div></td><td class="code"><div><pre><span></span><code><span class="k">def</span><span class="w"> </span><span class="nf">calc_camera_look_at_rotation</span><span class="p">(</span><span class="n">pos</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">,</span> <span class="n">target</span><span class="p">:</span> <span class="n">Vector3</span><span class="p">)</span> <span class="o">-&gt;</span> <span class="n">Quaternion</span><span class="p">:</span>
<span class="w">    </span><span class="sd">&quot;&quot;&quot;</span>
<span class="sd">    Compute the camera rotation quaternion required to look from `pos` to `target`.</span>

<span class="sd">    Assumes the camera&#39;s local forward is +X and the world up is +Z.</span>

<span class="sd">    Args:</span>
<span class="sd">        pos (Vector3): Camera position.</span>
<span class="sd">        target (Vector3): Target position.</span>

<span class="sd">    Returns:</span>
<span class="sd">        Quaternion: The rotation that makes the camera look at the target.</span>
<span class="sd">    &quot;&quot;&quot;</span>
    <span class="n">world_up</span> <span class="o">=</span> <span class="n">Vector3</span><span class="p">(</span><span class="mf">0.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">)</span>

    <span class="n">forward</span> <span class="o">=</span> <span class="n">normalize</span><span class="p">(</span><span class="n">target</span> <span class="o">-</span> <span class="n">pos</span><span class="p">)</span>  <span class="c1"># Camera forward (+X)</span>
    <span class="n">right</span> <span class="o">=</span> <span class="n">cross</span><span class="p">(</span><span class="n">world_up</span><span class="p">,</span> <span class="n">forward</span><span class="p">)</span>

    <span class="c1"># Handle degenerate cases where forward is parallel (or anti-parallel) to world_up.</span>
    <span class="k">if</span> <span class="n">length</span><span class="p">(</span><span class="n">right</span><span class="p">)</span> <span class="o">&lt;</span> <span class="mf">1e-6</span><span class="p">:</span>
        <span class="n">right</span> <span class="o">=</span> <span class="n">normalize</span><span class="p">(</span><span class="n">Vector3</span><span class="p">(</span><span class="mf">0.0</span><span class="p">,</span> <span class="mf">1.0</span><span class="p">,</span> <span class="mf">0.0</span><span class="p">))</span>  <span class="c1"># Pick any orthogonal direction.</span>
    <span class="k">else</span><span class="p">:</span>
        <span class="n">right</span> <span class="o">=</span> <span class="n">normalize</span><span class="p">(</span><span class="n">right</span><span class="p">)</span>

    <span class="n">up</span> <span class="o">=</span> <span class="n">cross</span><span class="p">(</span><span class="n">forward</span><span class="p">,</span> <span class="n">right</span><span class="p">)</span>

    <span class="c1"># Build rotation matrix (column-major, right-handed).</span>
    <span class="n">m00</span><span class="p">,</span> <span class="n">m01</span><span class="p">,</span> <span class="n">m02</span> <span class="o">=</span> <span class="n">forward</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">right</span><span class="o">.</span><span class="n">x</span><span class="p">,</span> <span class="n">up</span><span class="o">.</span><span class="n">x</span>
    <span class="n">m10</span><span class="p">,</span> <span class="n">m11</span><span class="p">,</span> <span class="n">m12</span> <span class="o">=</span> <span class="n">forward</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">right</span><span class="o">.</span><span class="n">y</span><span class="p">,</span> <span class="n">up</span><span class="o">.</span><span class="n">y</span>
    <span class="n">m20</span><span class="p">,</span> <span class="n">m21</span><span class="p">,</span> <span class="n">m22</span> <span class="o">=</span> <span class="n">forward</span><span class="o">.</span><span class="n">z</span><span class="p">,</span> <span class="n">right</span><span class="o">.</span><span class="n">z</span><span class="p">,</span> <span class="n">up</span><span class="o">.</span><span class="n">z</span>

    <span class="n">trace</span> <span class="o">=</span> <span class="n">m00</span> <span class="o">+</span> <span class="n">m11</span> <span class="o">+</span> <span class="n">m22</span>

    <span class="k">if</span> <span class="n">trace</span> <span class="o">&gt;</span> <span class="mf">0.0</span><span class="p">:</span>
        <span class="n">s</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sqrt</span><span class="p">(</span><span class="n">trace</span> <span class="o">+</span> <span class="mf">1.0</span><span class="p">)</span> <span class="o">*</span> <span class="mf">2.0</span>
        <span class="n">w</span> <span class="o">=</span> <span class="mf">0.25</span> <span class="o">*</span> <span class="n">s</span>
        <span class="n">x</span> <span class="o">=</span> <span class="p">(</span><span class="n">m21</span> <span class="o">-</span> <span class="n">m12</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">y</span> <span class="o">=</span> <span class="p">(</span><span class="n">m02</span> <span class="o">-</span> <span class="n">m20</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">z</span> <span class="o">=</span> <span class="p">(</span><span class="n">m10</span> <span class="o">-</span> <span class="n">m01</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
    <span class="k">elif</span> <span class="n">m00</span> <span class="o">&gt;</span> <span class="n">m11</span> <span class="ow">and</span> <span class="n">m00</span> <span class="o">&gt;</span> <span class="n">m22</span><span class="p">:</span>
        <span class="n">s</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sqrt</span><span class="p">(</span><span class="mf">1.0</span> <span class="o">+</span> <span class="n">m00</span> <span class="o">-</span> <span class="n">m11</span> <span class="o">-</span> <span class="n">m22</span><span class="p">)</span> <span class="o">*</span> <span class="mf">2.0</span>
        <span class="n">w</span> <span class="o">=</span> <span class="p">(</span><span class="n">m21</span> <span class="o">-</span> <span class="n">m12</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">x</span> <span class="o">=</span> <span class="mf">0.25</span> <span class="o">*</span> <span class="n">s</span>
        <span class="n">y</span> <span class="o">=</span> <span class="p">(</span><span class="n">m01</span> <span class="o">+</span> <span class="n">m10</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">z</span> <span class="o">=</span> <span class="p">(</span><span class="n">m02</span> <span class="o">+</span> <span class="n">m20</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
    <span class="k">elif</span> <span class="n">m11</span> <span class="o">&gt;</span> <span class="n">m22</span><span class="p">:</span>
        <span class="n">s</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sqrt</span><span class="p">(</span><span class="mf">1.0</span> <span class="o">+</span> <span class="n">m11</span> <span class="o">-</span> <span class="n">m00</span> <span class="o">-</span> <span class="n">m22</span><span class="p">)</span> <span class="o">*</span> <span class="mf">2.0</span>
        <span class="n">w</span> <span class="o">=</span> <span class="p">(</span><span class="n">m02</span> <span class="o">-</span> <span class="n">m20</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">x</span> <span class="o">=</span> <span class="p">(</span><span class="n">m01</span> <span class="o">+</span> <span class="n">m10</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">y</span> <span class="o">=</span> <span class="mf">0.25</span> <span class="o">*</span> <span class="n">s</span>
        <span class="n">z</span> <span class="o">=</span> <span class="p">(</span><span class="n">m12</span> <span class="o">+</span> <span class="n">m21</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
    <span class="k">else</span><span class="p">:</span>
        <span class="n">s</span> <span class="o">=</span> <span class="n">math</span><span class="o">.</span><span class="n">sqrt</span><span class="p">(</span><span class="mf">1.0</span> <span class="o">+</span> <span class="n">m22</span> <span class="o">-</span> <span class="n">m00</span> <span class="o">-</span> <span class="n">m11</span><span class="p">)</span> <span class="o">*</span> <span class="mf">2.0</span>
        <span class="n">w</span> <span class="o">=</span> <span class="p">(</span><span class="n">m10</span> <span class="o">-</span> <span class="n">m01</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">x</span> <span class="o">=</span> <span class="p">(</span><span class="n">m02</span> <span class="o">+</span> <span class="n">m20</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">y</span> <span class="o">=</span> <span class="p">(</span><span class="n">m12</span> <span class="o">+</span> <span class="n">m21</span><span class="p">)</span> <span class="o">/</span> <span class="n">s</span>
        <span class="n">z</span> <span class="o">=</span> <span class="mf">0.25</span> <span class="o">*</span> <span class="n">s</span>

    <span class="k">return</span> <span class="n">Quaternion</span><span class="p">(</span><span class="n">w</span><span class="p">,</span> <span class="n">x</span><span class="p">,</span> <span class="n">y</span><span class="p">,</span> <span class="n">z</span><span class="p">)</span>
</code></pre></div></td></tr></table></div>
            </details>
    </div>

</div>

<div class="doc doc-object doc-attribute">



<h2 id="tongsim.math.geometry.geometry.dot" class="doc doc-heading">
            <span class="doc doc-object-name doc-attribute-name">tongsim.math.geometry.geometry.dot</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-module-attribute"><code>module-attribute</code></small>
  </span>

<a href="#tongsim.math.geometry.geometry.dot" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="n">dot</span> <span class="o">=</span> <span class="n"><span title="pyglm.glm.dot">dot</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

    </div>

</div>

<div class="doc doc-object doc-attribute">



<h2 id="tongsim.math.geometry.geometry.cross" class="doc doc-heading">
            <span class="doc doc-object-name doc-attribute-name">tongsim.math.geometry.geometry.cross</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-module-attribute"><code>module-attribute</code></small>
  </span>

<a href="#tongsim.math.geometry.geometry.cross" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="n">cross</span> <span class="o">=</span> <span class="n"><span title="pyglm.glm.cross">cross</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

    </div>

</div>

<div class="doc doc-object doc-attribute">



<h2 id="tongsim.math.geometry.geometry.normalize" class="doc doc-heading">
            <span class="doc doc-object-name doc-attribute-name">tongsim.math.geometry.geometry.normalize</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-module-attribute"><code>module-attribute</code></small>
  </span>

<a href="#tongsim.math.geometry.geometry.normalize" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="n">normalize</span> <span class="o">=</span> <span class="n"><span title="pyglm.glm.normalize">normalize</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

    </div>

</div>

<div class="doc doc-object doc-attribute">



<h2 id="tongsim.math.geometry.geometry.length" class="doc doc-heading">
            <span class="doc doc-object-name doc-attribute-name">tongsim.math.geometry.geometry.length</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-module-attribute"><code>module-attribute</code></small>
  </span>

<a href="#tongsim.math.geometry.geometry.length" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="n">length</span> <span class="o">=</span> <span class="n"><span title="pyglm.glm.length">length</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

    </div>

</div>

<div class="doc doc-object doc-attribute">



<h2 id="tongsim.math.geometry.geometry.lerp" class="doc doc-heading">
            <span class="doc doc-object-name doc-attribute-name">tongsim.math.geometry.geometry.lerp</span>


  <span class="doc doc-labels">
      <small class="doc doc-label doc-label-module-attribute"><code>module-attribute</code></small>
  </span>

<a href="#tongsim.math.geometry.geometry.lerp" class="headerlink" title="Permanent link">&para;</a></h2>
<div class="language-python doc-signature highlight"><pre><span></span><code><span class="n">lerp</span> <span class="o">=</span> <span class="n"><span title="pyglm.glm.lerp">lerp</span></span>
</code></pre></div>

    <div class="doc doc-contents first">

    </div>

</div>
</div>
