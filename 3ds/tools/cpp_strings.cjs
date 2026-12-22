// Read C/C++ literals without confusing URLs, comments or character literals.
function strings(source) {
 const out=[];let i=0;
 while(i<source.length){
  if(source.startsWith('//',i)){let end=source.indexOf('\n',i+2);i=end<0?source.length:end+1;continue;}
  if(source.startsWith('/*',i)){let end=source.indexOf('*/',i+2);i=end<0?source.length:end+2;continue;}
  let quote=source[i];if(quote!=='"'&&quote!=="'"){i++;continue;}
  let value='';i++;
  while(i<source.length&&source[i]!==quote){
   if(source[i]==='\\'&&i+1<source.length){i++;const escape=source[i++];value+=({n:'\n',r:'\r',t:'\t','\\':'\\','"':'"',"'":"'"})[escape]??escape;}
   else value+=source[i++];
  }
  i++;if(quote==='"')out.push(value);
 }
 return out;
}
module.exports={strings};
