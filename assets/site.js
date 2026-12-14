(()=>{
const conf=window.PORTFOLIO_CONFIG||{};
const name=(conf.displayName||'Andrew Obrzut').trim();
document.querySelectorAll('[data-display-name]').forEach(el=>{el.textContent=name});
const toggle=document.getElementById('mobileMenuToggle'),menu=document.getElementById('menu');
if(toggle&&menu){toggle.addEventListener('click',()=>{const isOpen=toggle.getAttribute('aria-expanded')==='true';toggle.setAttribute('aria-expanded',String(!isOpen));menu.classList.toggle('open',!isOpen);});menu.querySelectorAll('a').forEach(a=>a.addEventListener('click',()=>{menu.classList.remove('open');toggle.setAttribute('aria-expanded','false')}));}
const review=String(conf.codeReviewUrl||'').trim();
if(review&&/^https:\/\//i.test(review)){
 document.querySelectorAll('[data-video-link]').forEach(el=>{el.href=review;el.classList.remove('hidden')});
 document.querySelectorAll('[data-video-missing]').forEach(el=>el.classList.add('hidden'));
}
const email=String(conf.email||'').trim();
if(email&&/^.+@.+\..+$/.test(email))document.querySelectorAll('[data-email-link]').forEach(el=>{el.href='mailto:'+email;el.classList.remove('hidden')});
const image=document.querySelector('[data-scene-image]');
if(image){const camera=document.querySelector('[data-camera-select]'),culling=document.querySelector('[data-culling-select]');
 const update=()=>{const cam=camera.value,unculled=culling.value==='off';image.src='../demos/cs330/'+cam+(unculled?'_unculled':'')+'.svg';image.alt='CS 330 software rendered scene, '+cam+' camera, visibility culling '+(unculled?'off':'on');};
 camera.addEventListener('change',update);culling.addEventListener('change',update);update();}
const records=document.querySelector('[data-preview-records]');
if(records){const filter=document.querySelector('[data-animal-type]'),search=document.querySelector('[data-animal-search]');
 fetch('../data/sample_preview.json').then(r=>{if(!r.ok)throw Error('Data unavailable');return r.json()}).then(rows=>{const update=()=>{const q=search.value.toLowerCase().trim(),species=filter.value;const found=rows.filter(x=>(!species||x.animal_type===species)&&(!q||String(x.breed||'').toLowerCase().includes(q)||String(x.name||'').toLowerCase().includes(q)));records.innerHTML=found.slice(0,12).map(x=>'<tr><td>'+escapeHtml(x.animal_id)+'</td><td>'+escapeHtml(x.name)+'</td><td>'+escapeHtml(x.animal_type)+'</td><td>'+escapeHtml(x.breed)+'</td><td>'+escapeHtml(x.outcome_type)+'</td></tr>').join('')||'<tr><td colspan="5">No sample records match those filters.</td></tr>';document.querySelector('[data-count]').textContent=found.length+' of '+rows.length+' sample records';};filter.addEventListener('change',update);search.addEventListener('input',update);update();}).catch(()=>{records.innerHTML='<tr><td colspan="5">Open this site through a web server to load the interactive sample.</td></tr>';});}
function escapeHtml(value){return String(value==null?'':value).replace(/[&<>"']/g,ch=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[ch]));}
})();
