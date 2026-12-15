import * as THREE from 'three';

export const representable = point => point?.every(x => Number.isFinite(Math.fround(x)));
const sum = (a, b) => a.map((x, i) => x + b[i]);
const vector = point => new THREE.Vector3().fromArray(point);
const vertical = new THREE.Vector3(0, 1, 0);

export class ReviewOverlays {
  constructor(scene) {
    this.layer = new THREE.Group();
    scene.add(this.layer);
    this.markers = [];
  }

  resize(camera) {
    for (const marker of this.markers)
      marker.scale.setScalar(Math.max(camera.near * 0.02, camera.position.distanceTo(marker.position) * 0.009));
  }

  update({fields, overlaps, tails, pinned, selected, place, units}) {
    for (const child of [...this.layer.children]) {
      if (!child.isSprite) child.geometry.dispose();
      child.material.dispose();
      child.removeFromParent();
    }
    this.markers.length = 0;
    const marker = (position, colour, geometry) => {
      const mesh = new THREE.Mesh(geometry, new THREE.MeshBasicMaterial({color: colour, depthTest: false}));
      mesh.position.fromArray(position);
      mesh.renderOrder = 6;
      this.markers.push(mesh);
      this.layer.add(mesh);
    };
    const sphere = (position, radius, material, angle = Math.PI, direction = null) => {
      const mesh = new THREE.Mesh(new THREE.SphereGeometry(1, 40, 24, 0, Math.PI * 2, 0, angle), material);
      mesh.position.fromArray(position);
      mesh.scale.setScalar(radius);
      if (direction) mesh.quaternion.setFromUnitVectors(vertical, vector(direction));
      this.layer.add(mesh);
    };
    for (const p of pinned) marker(p, '#e4c58b', new THREE.BoxGeometry(1, 1, 1));
    for (const {point, radius} of selected) {
      const mesh = new THREE.Sprite(new THREE.SpriteMaterial({color: '#e8f6f5', opacity: 0.23,
        transparent: true, depthWrite: false, depthTest: false}));
      mesh.position.fromArray(point);
      mesh.scale.setScalar(radius * 2.6);
      // Sprites share the built-in geometry.
      this.layer.add(mesh);
    }
    for (const f of fields) {
      if (representable(f.point)) marker(f.point, f.colour, new THREE.OctahedronGeometry(1));
      if (!f.representable) continue;
      sphere(f.point, f.scaledRadius, new THREE.MeshBasicMaterial({
        color: f.colour, transparent: true, opacity: 0.10, depthWrite: false, side: THREE.DoubleSide}));
      sphere(f.point, f.scaledRadius, new THREE.MeshBasicMaterial({
        color: f.colour, transparent: true, opacity: 0.13, depthWrite: false, wireframe: true}));
    }
    for (const {pair, kind, sphere: smaller, angles, direction} of overlaps) {
      const material = () => new THREE.MeshBasicMaterial({
        color: '#f4e8ff', transparent: true, opacity: 0.36, depthWrite: false, side: THREE.DoubleSide});
      if (kind === 'contained') {
        sphere(pair[smaller].point, pair[smaller].scaledRadius, material());
      } else if (kind === 'lens') {
        pair.forEach((f, i) => sphere(f.point, f.scaledRadius, material(),
          angles[i], i ? direction.map(x => -x) : direction));
      }
    }
    for (const {result} of tails) {
      if (!result) continue;
      const current = place(result.current);
      if (!representable(current)) continue;
      if (result.estimate) {
        const delta = result.estimate.extension.map(n => n / units);
        const end = sum(current, delta), length = Math.hypot(...delta);
        if (representable(end) && Number.isFinite(length) && length > 0) {
          const geometry = new THREE.BufferGeometry().setFromPoints([vector(current), vector(end)]);
          const line = new THREE.Line(geometry, new THREE.LineDashedMaterial({
            color: '#ffd279', dashSize: length / 15, gapSize: length / 30, depthTest: false, depthWrite: false}));
          line.computeLineDistances();
          line.renderOrder = 7;
          this.layer.add(line);
        }
      }
      const segments = new Map();
      for (const sample of [...result.recorded, {relative: [0, 0, 0], segment: result.segment}]) {
        const point = sum(current, sample.relative.map(n => n / units));
        if (!representable(point)) continue;
        if (!segments.has(sample.segment)) segments.set(sample.segment, []);
        segments.get(sample.segment).push(point);
      }
      const recorded = [...segments.values()].flat();
      const geometry = new THREE.BufferGeometry().setFromPoints(recorded.map(vector));
      const points = new THREE.Points(geometry, new THREE.PointsMaterial({color: '#bee7f4', size: 6,
        sizeAttenuation: false, depthTest: false, depthWrite: false}));
      points.renderOrder = 8;
      for (const segment of segments.values()) {
        if (segment.length < 2) continue;
        this.layer.add(new THREE.Line(new THREE.BufferGeometry().setFromPoints(segment.map(vector)),
          new THREE.LineBasicMaterial({color: '#bee7f4', depthWrite: false})));
      }
      this.layer.add(points);
    }
  }
}
